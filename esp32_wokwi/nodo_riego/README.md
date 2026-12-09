# Nodo de riego ESP32 con el protocolo de RiegoIoT-App (EVA3)

Versión corregida tras la EVA2. El ESP32 de Wokwi habla **el mismo protocolo que la app Android** [RiegoIoT-App](https://github.com/rodrigocutinoa/RiegoIoT-App), así que la app en el rol **Panel** lo controla directamente. Reemplaza a `nodo_sensor` + `nodo_control` (EVA1), que usaban un protocolo propio y un segundo ESP32 como panel.

| | |
|---|---|
| Tópicos | `riego/lectura`, `riego/estado/<clave>` (retenido), `riego/cmd`, `riego/ack`, `riego/estado/enlace` (Last Will) |
| Mensaje | `<hora en ms>\|TIPO;clave;valor`, cifrado con AES-256-GCM (tópico como AAD), en Base64 con el IV de 12 bytes |
| Clave | PBKDF2-HMAC-SHA256 del código de 6 dígitos, sal `RiegoIoT-v1`, 120 000 iteraciones (igual que `Cripto.kt`) |
| Rechaza | Mensajes que no se descifran, con formato o rango inválido, de otro tópico y comandos con más de 30 s (hora NTP) |
| Modos | AUTO (umbral 35 %, histéresis 5 %), MANUAL y SEGURO (sin enlace, bomba apagada) |
| Pines | DHT22 GPIO15 · potenciómetro GPIO34 (ADC1) · relé GPIO26 · LED de falla GPIO4 |

## Cómo correrlo

1. Abrir <https://wokwi.com/projects/new/esp32>.
2. Pegar `nodo_riego.ino` en `sketch.ino` y `diagram.json` en `diagram.json`.
3. En **Library Manager**, agregar `PubSubClient` y `DHT sensor library`.
4. Iniciar la simulación. Al arrancar deriva la clave (en Wokwi tarda ~1–2 min; en una placa real, pocos segundos) e imprime la huella `c67c9877` para el código de la demo `123456`.
5. Conectar el panel a `broker.hivemq.com:1883` con el mismo código:
   - **App Android:** pantalla Conexión, rol Panel, dirección `broker.hivemq.com`, puerto `1883`, código `123456`.
   - **Panel de prueba web:** [`panel-prueba.html`](panel-prueba.html), con el mismo cifrado de la app (WebCrypto), por WebSocket a `wss://broker.hivemq.com:8884`. Tiene botones para las pruebas de seguridad (otro código, comando vencido, otro tópico).

**Prueba de falla (H5):** escribir `cortar` en el monitor serial apaga el Wi-Fi 25 s. El nodo pasa a SEGURO con la bomba apagada y el broker publica el Last Will.

Para cambiar el código, el broker o el Wi-Fi: copiar `secretos.example.h` como `secretos.h` (no se sube a GitHub).

**Límites (demo):** broker público sin TLS y código de 6 dígitos con sal fija. En producción: broker propio con TLS y credenciales por dispositivo, y claves por instalación (ECDH o Android Keystore).
