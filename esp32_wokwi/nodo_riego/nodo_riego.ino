/*
  ============================================================================
  EVA3 - TI3V42 Aplicaciones Moviles para IoT - INACAP
  NODO DE RIEGO ESP32 con el protocolo de RiegoIoT-App (simulado en Wokwi)
  ----------------------------------------------------------------------------
  Version corregida tras la EVA2: el ESP32 habla el mismo protocolo que la app
  Android, asi que la app (rol Panel) lo controla directamente.

  Protocolo (igual que RiegoIoT-App, enlace/Mensaje.kt y enlace/MqttEnlace.kt):
    riego/lectura          nodo -> panel  LECTURA;suelo;42 · LECTURA;temp;24.5
    riego/estado/<clave>   nodo -> panel  ESTADO;bomba;ON · ESTADO;modo;AUTO · ESTADO;umbral;35 (retenido)
    riego/cmd              panel -> nodo  CMD;bomba;ON · CMD;modo;AUTO · CMD;umbral;40
    riego/ack              nodo -> panel  ACK;bomba;ON (confirma cada comando aceptado)
    riego/estado/enlace    Last Will      ESTADO;enlace;CAIDO (si el nodo se cae)

  Cada mensaje viaja como Base64(iv de 12 bytes + AES-GCM("<hora en ms>|TIPO;clave;valor")),
  con el topico como dato autenticado (AAD). La clave AES-256 sale de
  PBKDF2-SHA256(codigo de 6 digitos, sal "RiegoIoT-v1", 120 000 iteraciones).
  Se rechazan: mensajes que no se descifran (otro codigo o alterados), con
  formato o valores fuera de rango, en un topico que no les corresponde, y
  comandos con mas de 30 s (contra la repeticion de mensajes grabados).

  Modos:
  - AUTO: enciende la bomba bajo el umbral y la apaga al llegar a umbral + 5 %.
  - MANUAL: la bomba obedece los comandos del operador (app).
  - SEGURO: si se corta la conexion con el broker, la bomba se apaga y queda
    asi hasta que el operador vuelva a pedir AUTO o encienda la bomba.

  Librerias: "DHT sensor library", "Adafruit Unified Sensor", "PubSubClient".
  El cifrado usa mbedtls, que ya viene con el ESP32.
  ============================================================================
*/

#include <WiFi.h>
#include <PubSubClient.h>
#include <Preferences.h>
#include <DHT.h>
#include <sys/time.h>
#include <time.h>
#include "mbedtls/md.h"
#include "mbedtls/gcm.h"
#include "mbedtls/base64.h"

#if __has_include("secretos.h")
#include "secretos.h"
#endif
#ifndef CODIGO_VINCULACION
#define CODIGO_VINCULACION "123456"   // Codigo de la demo (el mismo de la app)
#endif
#ifndef MQTT_BROKER
#define MQTT_BROKER "broker.hivemq.com"
#endif
#ifndef MQTT_PUERTO
#define MQTT_PUERTO 1883
#endif
#ifndef WIFI_SSID
#define WIFI_SSID "Wokwi-GUEST"
#endif
#ifndef WIFI_CLAVE
#define WIFI_CLAVE ""
#endif

// ---------------------------------------------------------------------------
// Pines (ESP32 DevKit). El sensor de suelo va en el ADC1 (GPIO32-39):
// el ADC2 no funciona mientras el WiFi esta activo.
// ---------------------------------------------------------------------------
const uint8_t PIN_DHT     = 15;
const uint8_t PIN_SUELO   = 34;
const uint8_t PIN_RELE    = 26;
const uint8_t PIN_LED_EST = 4;    // Rojo: falla, modo SEGURO o sin conexion
#define DHT_TIPO DHT22
const bool RELE_ACTIVO_EN_BAJO = false;   // El rele de Wokwi se activa con HIGH

// Calibracion del sensor de suelo (ADC de 12 bits). En Wokwi: izquierda = seco.
const int ADC_SUELO_SECO   = 200;
const int ADC_SUELO_MOJADO = 3900;
const int ADC_MIN_VALIDO   = 50;     // En el extremo = sensor desconectado
const int ADC_MAX_VALIDO   = 4050;   // En el extremo = cortocircuito

// Tiempos (ms), los mismos de la app en el rol Nodo
const unsigned long INTERVALO_MUESTREO_MS = 1000;
const unsigned long INTERVALO_LECTURA_MS  = 5000;    // publica lecturas cada 5 s
const unsigned long INTERVALO_ESTADO_MS   = 15000;   // repite el estado cada 15 s
const unsigned long REINTENTO_MQTT_MS     = 5000;
const unsigned long BOMBA_MAX_ON_MS       = 300000;  // enclavamiento: 5 min de riego continuo
const unsigned long BOMBA_DESCANSO_MS     = 60000;   // y 1 min de descanso
const long long     VENTANA_CMD_MS        = 30000;   // comandos de mas de 30 s se rechazan

const uint8_t UMBRAL_MIN = 10, UMBRAL_MAX = 90, UMBRAL_DEFECTO = 35, HISTERESIS = 5;

const char *TOPICO_LECTURA = "riego/lectura";
const char *TOPICO_CMD     = "riego/cmd";
const char *TOPICO_ACK     = "riego/ack";
const char *TOPICO_ENLACE  = "riego/estado/enlace";

// ---------------------------------------------------------------------------
// Estado
// ---------------------------------------------------------------------------
WiFiClient clienteRed;
PubSubClient mqtt(clienteRed);
Preferences preferencias;
DHT dht(PIN_DHT, DHT_TIPO);

uint8_t clave[32];                 // AES-256, derivada del codigo de vinculacion
String  modo = "AUTO";
bool    bomba = false;
uint8_t umbral = UMBRAL_DEFECTO;
int     suelo = -1;                // -1 = sin lectura valida
float   temperatura = NAN;
int     sueloPublicado = -1;
bool    fallaSuelo = false, fallaDht = false, enDescanso = false;
uint32_t rechazados = 0;
bool    estabaConectado = false;
char    willCifrado[160];

unsigned long ultimoMuestreoMs = 0, ultimaLecturaMs = 0, ultimoEstadoMs = 0;
unsigned long ultimoIntentoMqttMs = 0, inicioBombaMs = 0, inicioDescansoMs = 0;

// ===========================================================================
// Criptografia (igual que seguridad/Cripto.kt de la app)
// ===========================================================================

// PBKDF2-HMAC-SHA256 con una salida de 32 bytes (un solo bloque), con mbedtls,
// que usa el acelerador SHA del ESP32. En Wokwi tarda ~50 s (una vez, al arrancar);
// en una placa real, unos pocos segundos.
void derivarClave(const char *codigo, uint8_t salida[32]) {
  const char *sal = "RiegoIoT-v1";
  const uint32_t ITERACIONES = 120000;
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
  mbedtls_md_hmac_starts(&ctx, (const uint8_t *)codigo, strlen(codigo));

  uint8_t u[32];
  const uint8_t bloque[4] = {0, 0, 0, 1};
  mbedtls_md_hmac_update(&ctx, (const uint8_t *)sal, strlen(sal));
  mbedtls_md_hmac_update(&ctx, bloque, 4);
  mbedtls_md_hmac_finish(&ctx, u);
  memcpy(salida, u, 32);
  for (uint32_t i = 1; i < ITERACIONES; i++) {
    mbedtls_md_hmac_reset(&ctx);
    mbedtls_md_hmac_update(&ctx, u, 32);
    mbedtls_md_hmac_finish(&ctx, u);
    for (int j = 0; j < 32; j++) salida[j] ^= u[j];
  }
  mbedtls_md_free(&ctx);
}

long long ahoraMs() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (long long)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}

bool horaValida() { return time(NULL) > 1700000000; }   // ya sincronizo con NTP

// Base64(iv + AES-GCM(texto) + etiqueta), con el topico como AAD.
bool cifrar(const char *texto, const char *topico, char *salida, size_t largoSalida) {
  size_t n = strlen(texto);
  uint8_t datos[12 + 128 + 16];
  if (n > 128) return false;
  for (int i = 0; i < 12; i += 4) {
    uint32_t r = esp_random();
    memcpy(datos + i, &r, 4);
  }
  mbedtls_gcm_context gcm;
  mbedtls_gcm_init(&gcm);
  mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, clave, 256);
  int r = mbedtls_gcm_crypt_and_tag(&gcm, MBEDTLS_GCM_ENCRYPT, n, datos, 12,
                                    (const uint8_t *)topico, strlen(topico),
                                    (const uint8_t *)texto, datos + 12, 16, datos + 12 + n);
  mbedtls_gcm_free(&gcm);
  if (r != 0) return false;
  size_t escritos = 0;
  if (mbedtls_base64_encode((uint8_t *)salida, largoSalida, &escritos, datos, 12 + n + 16) != 0) return false;
  salida[escritos] = '\0';
  return true;
}

// Devuelve false si no se puede descifrar: otro codigo, otro topico o datos alterados.
bool descifrar(const char *base64, const char *topico, char *texto, size_t largoTexto) {
  uint8_t datos[12 + 128 + 16];
  size_t n = 0;
  if (mbedtls_base64_decode(datos, sizeof(datos), &n, (const uint8_t *)base64, strlen(base64)) != 0) return false;
  if (n < 12 + 16 + 1 || n - 28 >= largoTexto) return false;
  size_t largo = n - 28;
  mbedtls_gcm_context gcm;
  mbedtls_gcm_init(&gcm);
  mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, clave, 256);
  int r = mbedtls_gcm_auth_decrypt(&gcm, largo, datos, 12, (const uint8_t *)topico, strlen(topico),
                                   datos + 12 + largo, 16, datos + 12, (uint8_t *)texto);
  mbedtls_gcm_free(&gcm);
  if (r != 0) return false;
  texto[largo] = '\0';
  return true;
}

// ===========================================================================
// Envio de mensajes
// ===========================================================================
void enviar(const char *tipo, const char *claveMsg, const char *valor) {
  char topico[40];
  if (strcmp(tipo, "LECTURA") == 0) strcpy(topico, TOPICO_LECTURA);
  else if (strcmp(tipo, "ACK") == 0) strcpy(topico, TOPICO_ACK);
  else snprintf(topico, sizeof(topico), "riego/estado/%s", claveMsg);
  bool retenido = strcmp(tipo, "ESTADO") == 0;

  char texto[96], carga[200];
  snprintf(texto, sizeof(texto), "%lld|%s;%s;%s", ahoraMs(), tipo, claveMsg, valor);
  if (!mqtt.connected() || !cifrar(texto, topico, carga, sizeof(carga))) return;
  mqtt.publish(topico, carga, retenido);
  Serial.printf("[TX] %-20s %s;%s;%s  (cifrado: %.16s...)\n", topico, tipo, claveMsg, valor, carga);
}

void publicarLecturas() {
  char txt[12];
  if (suelo >= 0) {
    snprintf(txt, sizeof(txt), "%d", suelo);
    enviar("LECTURA", "suelo", txt);
    sueloPublicado = suelo;
  }
  if (!isnan(temperatura)) {
    snprintf(txt, sizeof(txt), "%.1f", temperatura);
    enviar("LECTURA", "temp", txt);
  }
}

void publicarEstado() {
  char txt[6];
  enviar("ESTADO", "modo", modo.c_str());
  enviar("ESTADO", "bomba", bomba ? "ON" : "OFF");
  snprintf(txt, sizeof(txt), "%u", umbral);
  enviar("ESTADO", "umbral", txt);
}

// ===========================================================================
// Actuador y modos
// ===========================================================================
void ponerBomba(bool encendida) {
  if (encendida == bomba) return;
  if (encendida) inicioBombaMs = millis();
  bomba = encendida;
  digitalWrite(PIN_RELE, (encendida != RELE_ACTIVO_EN_BAJO) ? HIGH : LOW);
  char txtSuelo[12];
  if (suelo < 0) strcpy(txtSuelo, "sin lectura");
  else snprintf(txtSuelo, sizeof(txtSuelo), "%d %%", suelo);
  Serial.printf("[BOMBA] %s (modo %s, suelo %s, umbral %u %%)\n",
                encendida ? "ENCENDIDA" : "APAGADA", modo.c_str(), txtSuelo, umbral);
  enviar("ESTADO", "bomba", encendida ? "ON" : "OFF");
}

void cambiarModo(const char *nuevo) {
  if (modo == nuevo) return;
  modo = nuevo;
  Serial.printf("[MODO] %s\n", nuevo);
  enviar("ESTADO", "modo", nuevo);
}

// Modo AUTO con histeresis: enciende bajo el umbral, apaga al llegar a umbral + 5 %.
void evaluarAuto() {
  if (modo != "AUTO") return;
  if (fallaSuelo || enDescanso) { ponerBomba(false); return; }
  if (suelo < 0) return;
  if (suelo < umbral && !bomba) ponerBomba(true);
  else if (suelo >= umbral + HISTERESIS && bomba) ponerBomba(false);
}

// Enclavamiento: limita el riego continuo para no quemar la bomba ni inundar.
void vigilarBomba() {
  unsigned long ahora = millis();
  if (bomba && ahora - inicioBombaMs >= BOMBA_MAX_ON_MS) {
    enDescanso = true;
    inicioDescansoMs = ahora;
    Serial.println("[ENCLAVAMIENTO] Tiempo maximo de riego alcanzado");
    ponerBomba(false);
  }
  if (enDescanso && ahora - inicioDescansoMs >= BOMBA_DESCANSO_MS) {
    enDescanso = false;
    Serial.println("[ENCLAVAMIENTO] Fin del descanso de la bomba");
  }
}

// ===========================================================================
// Sensores
// ===========================================================================
void leerSensores() {
  long suma = 0;
  for (uint8_t i = 0; i < 8; i++) suma += analogRead(PIN_SUELO);
  int adc = suma / 8;
  bool falla = adc < ADC_MIN_VALIDO || adc > ADC_MAX_VALIDO;
  if (falla != fallaSuelo) {
    Serial.printf(falla ? "[FALLA] Sensor de suelo fuera de rango (ADC %d): no se riega\n"
                        : "[FALLA] Sensor de suelo normal otra vez (ADC %d)\n", adc);
  }
  fallaSuelo = falla;
  suelo = falla ? -1 : (int)constrain(map(adc, ADC_SUELO_SECO, ADC_SUELO_MOJADO, 0, 100), 0, 100);

  temperatura = dht.readTemperature();
  bool f = isnan(temperatura);
  if (f && !fallaDht) Serial.println("[FALLA] DHT22 sin lectura");
  fallaDht = f;
}

// ===========================================================================
// Comandos recibidos
// ===========================================================================
void rechazar(const char *motivo) {
  rechazados++;
  Serial.printf("[RECHAZADO #%lu] %s\n", (unsigned long)rechazados, motivo);
}

bool esEntero(const char *s, int &valor) {
  if (!*s || strlen(s) > 3) return false;
  for (const char *p = s; *p; p++) if (*p < '0' || *p > '9') return false;
  valor = atoi(s);
  return true;
}

void alRecibirMqtt(char *topico, byte *payload, unsigned int largo) {
  Serial.printf("[MQTT] Mensaje en %s (%u bytes)\n", topico, largo);
  if (strcmp(topico, TOPICO_CMD) != 0) return;
  char base64[200], texto[130];
  if (largo >= sizeof(base64)) { rechazar("mensaje demasiado largo"); return; }
  memcpy(base64, payload, largo);
  base64[largo] = '\0';

  if (!descifrar(base64, topico, texto, sizeof(texto))) {
    rechazar("no se pudo descifrar (otro codigo, otro topico o mensaje alterado)");
    return;
  }
  // texto = "<hora en ms>|CMD;clave;valor"
  char *barra = strchr(texto, '|');
  if (!barra) { rechazar("formato"); return; }
  *barra = '\0';
  long long hora = atoll(texto);
  char *tipo = barra + 1;
  char *p1 = strchr(tipo, ';');
  char *p2 = p1 ? strchr(p1 + 1, ';') : NULL;
  if (!p1 || !p2 || strchr(p2 + 1, ';')) { rechazar("formato"); return; }
  *p1 = '\0'; *p2 = '\0';
  const char *claveMsg = p1 + 1, *valor = p2 + 1;
  if (strcmp(tipo, "CMD") != 0) { rechazar("tipo no permitido en riego/cmd"); return; }

  if (!horaValida()) { rechazar("sin hora NTP: no se puede comprobar la vigencia"); return; }
  long long edad = ahoraMs() - hora;
  if (edad > VENTANA_CMD_MS || edad < -VENTANA_CMD_MS) {
    char m[64];
    snprintf(m, sizeof(m), "comando vencido (%lld s)", edad / 1000);
    rechazar(m);
    return;
  }

  Serial.printf("[RX] riego/cmd             CMD;%s;%s\n", claveMsg, valor);
  if (strcmp(claveMsg, "bomba") == 0 && (strcmp(valor, "ON") == 0 || strcmp(valor, "OFF") == 0)) {
    bool encender = strcmp(valor, "ON") == 0;
    if (encender && enDescanso) { rechazar("bomba en descanso (enclavamiento)"); return; }
    cambiarModo("MANUAL");   // un comando manual deja el nodo en MANUAL hasta pedir AUTO
    ponerBomba(encender);
  } else if (strcmp(claveMsg, "modo") == 0 && strcmp(valor, "AUTO") == 0) {
    cambiarModo("AUTO");
    evaluarAuto();
  } else if (strcmp(claveMsg, "umbral") == 0) {
    int u;
    if (!esEntero(valor, u) || u < UMBRAL_MIN || u > UMBRAL_MAX) { rechazar("umbral fuera de rango (10-90)"); return; }
    umbral = u;
    preferencias.putUChar("umbral", umbral);
    enviar("ESTADO", "umbral", valor);
    evaluarAuto();
  } else {
    rechazar("comando o valor no permitido");
    return;
  }
  enviar("ACK", claveMsg, valor);   // confirma el comando aceptado
}

// ===========================================================================
// Conectividad WiFi + MQTT (sin bloquear el control local)
// ===========================================================================
void conectarMqtt() {
  char id[32];
  // Identificador nuevo en cada conexion (como la app): el broker no confunde
  // esta sesion con una anterior que todavia no expira.
  snprintf(id, sizeof(id), "riego-esp32-%08lX", (unsigned long)esp_random());
  // Last Will: si el nodo se cae sin despedirse, el broker avisa al panel.
  char textoWill[64];
  snprintf(textoWill, sizeof(textoWill), "%lld|ESTADO;enlace;CAIDO", ahoraMs());
  cifrar(textoWill, TOPICO_ENLACE, willCifrado, sizeof(willCifrado));

  Serial.printf("[MQTT] Conectando a %s:%d ... ", MQTT_BROKER, MQTT_PUERTO);
  if (mqtt.connect(id, TOPICO_ENLACE, 0, false, willCifrado)) {
    Serial.println("OK");
    bool ok = mqtt.subscribe(TOPICO_CMD, 0);
    Serial.printf("[MQTT] Suscrito a %s: %s\n", TOPICO_CMD, ok ? "si" : "NO");
  } else {
    Serial.printf("fallo (estado %d), reintento en %lu s\n", mqtt.state(), REINTENTO_MQTT_MS / 1000);
  }
}

void gestionarConexion() {
  bool conectado = WiFi.status() == WL_CONNECTED && mqtt.connected();

  if (estabaConectado && !conectado) {
    // Falla segura: sin enlace, la bomba se apaga y el nodo pasa a SEGURO.
    Serial.println("[ENLACE] Conexion perdida -> modo SEGURO, bomba apagada");
    modo = "SEGURO";
    ponerBomba(false);
  }
  if (!estabaConectado && conectado) {
    publicarEstado();   // al (re)conectar, informa su estado real
    publicarLecturas();
    ultimoEstadoMs = ultimaLecturaMs = millis();
  }
  estabaConectado = conectado;

  if (WiFi.status() != WL_CONNECTED) return;   // el ESP32 se reconecta solo
  if (!mqtt.connected()) {
    unsigned long ahora = millis();
    if (ultimoIntentoMqttMs == 0 || ahora - ultimoIntentoMqttMs >= REINTENTO_MQTT_MS) {
      ultimoIntentoMqttMs = ahora;
      conectarMqtt();
    }
    return;
  }
  mqtt.loop();
}

// ===========================================================================
void setup() {
  digitalWrite(PIN_RELE, RELE_ACTIVO_EN_BAJO ? HIGH : LOW);   // bomba apagada al partir
  pinMode(PIN_RELE, OUTPUT);
  pinMode(PIN_LED_EST, OUTPUT);
  digitalWrite(PIN_LED_EST, HIGH);
  Serial.begin(115200);
  dht.begin();
  analogReadResolution(12);

  preferencias.begin("riego", false);
  uint8_t guardado = preferencias.getUChar("umbral", UMBRAL_DEFECTO);
  if (guardado >= UMBRAL_MIN && guardado <= UMBRAL_MAX) umbral = guardado;

  Serial.println("=== NODO DE RIEGO ESP32 - protocolo RiegoIoT-App (EVA3 TI3V42) ===");
  Serial.println("[CLAVE] Derivando la clave AES-256 del codigo de vinculacion (PBKDF2, 120 000 iteraciones)...");
  unsigned long t0 = millis();
  derivarClave(CODIGO_VINCULACION, clave);
  Serial.printf("[CLAVE] Lista en %lu ms. Huella: %02x%02x%02x%02x\n", millis() - t0, clave[0], clave[1], clave[2], clave[3]);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_CLAVE);
  Serial.printf("[WIFI] Conectando a %s", WIFI_SSID);
  unsigned long t1 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t1 < 30000) { delay(250); Serial.print("."); }
  Serial.printf("\n[WIFI] %s\n", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "sin conexion, se reintenta");

  configTime(0, 0, "pool.ntp.org", "time.google.com");   // hora real para la vigencia de los comandos
  for (int i = 0; i < 80 && !horaValida(); i++) delay(250);
  Serial.printf("[NTP] %s\n", horaValida() ? "hora sincronizada" : "sin hora todavia (los comandos se rechazan hasta sincronizar)");

  mqtt.setServer(MQTT_BROKER, MQTT_PUERTO);
  mqtt.setCallback(alRecibirMqtt);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(10);
  mqtt.setSocketTimeout(3);
  Serial.printf("[INICIO] Modo %s, umbral %u %%, histeresis %u %%\n", modo.c_str(), umbral, HISTERESIS);
}

// Prueba de falla (H5): escribir "cortar" en el monitor serial apaga el WiFi 25 s,
// como si se cayera el router. El nodo debe pasar a SEGURO y el broker debe
// publicar el Last Will (ESTADO;enlace;CAIDO) para el panel.
unsigned long volverWifiMs = 0;
void atenderConsola() {
  static String linea;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { linea += c; continue; }
    linea.trim();
    if (linea == "cortar") {
      Serial.println("[PRUEBA] WiFi apagado por 25 s (simula la caida del router)");
      WiFi.disconnect(false, false);
      volverWifiMs = millis() + 25000;
    } else if (linea.length()) {
      Serial.println("[CONSOLA] Comando disponible: cortar");
    }
    linea = "";
  }
  if (volverWifiMs && (long)(millis() - volverWifiMs) >= 0) {
    volverWifiMs = 0;
    Serial.println("[PRUEBA] WiFi encendido otra vez");
    WiFi.begin(WIFI_SSID, WIFI_CLAVE);
  }
}

void loop() {
  unsigned long ahora = millis();
  atenderConsola();
  gestionarConexion();

  if (ahora - ultimoMuestreoMs >= INTERVALO_MUESTREO_MS) {
    ultimoMuestreoMs = ahora;
    leerSensores();
    // Como al soltar el deslizador en la app: si el suelo cambio, primero se publica
    // la lectura y despues se aplica el modo AUTO (el panel ya tiene la humedad nueva).
    if (suelo >= 0 && abs(suelo - sueloPublicado) >= 2) {
      publicarLecturas();
      ultimaLecturaMs = ahora;
    }
    evaluarAuto();
  }
  if (ahora - ultimaLecturaMs >= INTERVALO_LECTURA_MS) {
    ultimaLecturaMs = ahora;
    publicarLecturas();
  }
  if (ahora - ultimoEstadoMs >= INTERVALO_ESTADO_MS) {
    ultimoEstadoMs = ahora;
    publicarEstado();
  }
  vigilarBomba();

  // Resincroniza la hora cada 30 s. En Wokwi el reloj simulado se atrasa (la
  // simulacion corre mas lenta que el tiempo real) y los comandos parecerian
  // venir del futuro; en una placa real basta con la sincronizacion normal.
  static unsigned long ultimoNtpMs = 0;
  if (WiFi.status() == WL_CONNECTED && ahora - ultimoNtpMs >= 30000) {
    ultimoNtpMs = ahora;
    configTime(0, 0, "pool.ntp.org", "time.google.com");
  }

  bool alerta = fallaSuelo || fallaDht || modo == "SEGURO" || !mqtt.connected();
  digitalWrite(PIN_LED_EST, alerta ? HIGH : LOW);
}
