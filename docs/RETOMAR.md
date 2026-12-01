# Retomar desde aquí (2026-11-30)

**Ahora se trabaja en una ThinkPad L14 con Windows.** Empezar por la primera sección. Las instrucciones para Mac se conservan más abajo.

## Para continuar (2026-11-30, ThinkPad L14 con Windows)

### Reunión con el profesor (2026-11-30 en la tarde)

**Qué mostrar:**
- [ENTREGA.md](https://github.com/rodrigocutinoa/RiegoIoT-App/blob/main/ENTREGA.md): resumen frente a lo pedido en el [issue #1](https://github.com/rodrigocutinoa/RiegoIoT-App/issues/1).
- Hitos 0 a 8 listos y pruebas P1–P14, 14 de 14, con captura cada una (hechas en el Mac el 2026-11-18).
- [Guion de la demo](https://github.com/rodrigocutinoa/RiegoIoT-App/blob/main/docs/DEMO.md), ensayado con dos emuladores en el Mac.
- Reportes [#114](https://github.com/Rixmerz/hertzbench/issues/114), [#115](https://github.com/Rixmerz/hertzbench/issues/115) y [#116](https://github.com/Rixmerz/hertzbench/issues/116), cerrados por el profesor; el #115 quedó corregido en hertzbench.

**Qué preguntar o confirmar:**
- [ ] ¿Revisó la entrega? El issue #1 sigue abierto y sin respuesta suya al aviso.
- [ ] La EVA2 es en pareja (Jenniffer y Rodrigo).
- [ ] ¿Espera un ESP32 emulado, o basta con el nodo simulado y la app en el rol Nodo?
- [ ] Fecha y formato de la demostración, y en qué equipo se presenta.
- [ ] ¿Está enviada la tarea en el AAI?
- [ ] ¿Le sirve un reporte de la prueba en Windows? Su documentación dice que ahí todavía no ha arrancado un emulador.

**Ojo:** al 2026-11-30 la app y la simulación **no corren en la ThinkPad**. Para mostrar algo en vivo hay que usar el Mac o preparar antes este equipo.

### Revisión del equipo (sin instalar nada todavía)

- **Repo:** `main` en `b31e947`, al día con GitHub antes de esta nota.
- **Equipo:** ThinkPad L14 Gen 4, i7-1355U, 24 GB de RAM, 383 GB libres, Iris Xe, Windows 11 Pro.
- **Instalado:** git y VS Code con Claude Code.
- **Falta:** clonar RiegoIoT-App (al lado de ProyectRiego), Android Studio con SDK y emuladores, hertzbench, Deno, GitHub CLI, mosquitto (para probar el puente a mano) y la guía del profesor en `_Document/`.
- **Plataforma de hipervisor de Windows:** desactivada.
- **MCP de hertzbench:** no conecta porque el binario no está instalado.

### Problemas al pasar de Mac a Windows

1. El emulador necesita la Plataforma de hipervisor activada (como administrador y con reinicio) y una imagen x86_64 en vez de arm64.
2. `preparar-mac.sh`, `probar-puente.sh` y `scripts/demo-emuladores.sh` (en la app) están hechos para macOS.
3. Los `.sh` quedan con CRLF al clonar en Windows; falta un `.gitattributes`.
4. El Mac usaba un hertzbench anterior a la 0.4.1 y la actual es la 0.4.4. Desde la 0.4.2 el broker corta clientes inactivos, publica el *Last Will* y cierra sesiones duplicadas: hay que repetir al menos la P6 y ensayar la demo.
5. Las cuentas y el historial quedaron en los emuladores del Mac.
6. Iris Xe no cumple el mínimo oficial para el emulador (4 GB de VRAM) y no se recomiendan los procesadores serie U. Plan B: un solo emulador con `riego-mqtt.yaml`.
7. El README y `DEMO.md` de la app solo explican macOS, y su `CLAUDE.md` tiene pendientes antiguos.

### Plan propuesto (falta aprobarlo)

1. Instalar Android Studio, Deno y GitHub CLI con `winget`.
2. Activar la Plataforma de hipervisor (PowerShell como administrador: `Enable-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform -All`) y reiniciar.
3. Descargar `hertzbench-windows-x64.exe` 0.4.4, verificar su SHA256 y dejarlo como `hertzbench.exe` en el PATH. El `.mcp.json` sirve sin cambios.
4. Clonar RiegoIoT-App al lado de ProyectRiego.
5. Descargar el SDK y crear los emuladores `Medium_Phone_API_37.0` y `Nodo_Riego`.
6. Compilar, correr las pruebas unitarias, repetir la P6 y ensayar la demo.
7. Crear los scripts para Windows y actualizar la documentación.

## Instrucciones para Mac (sesiones anteriores)

> **Para seguir en el Mac nuevo:**
>
> ```bash
> git clone https://github.com/rodrigocutinoa/ProyectRiego.git ~/Dev/Inacap/AppIoT/ProyectRiego
> cd ~/Dev/Inacap/AppIoT/ProyectRiego
> hertzbench/preparar-mac.sh
> code .
> ```
>
> Al abrir Claude Code, aprobar el servidor `hertzbench` y escribirle: *"lee docs/RETOMAR.md y sigamos"*.

Notas de la última sesión para seguir sin perder contexto, en este Mac o en otro. El detalle completo está en [EVA2_AVANCE.md](EVA2_AVANCE.md).

## Para continuar (2026-11-18, después del Hito 8)

- **Todos los hitos listos (0 a 8).** El guion de la demo está en [RiegoIoT-App/docs/DEMO.md](https://github.com/rodrigocutinoa/RiegoIoT-App/blob/main/docs/DEMO.md), ensayado con dos emuladores: Panel (`Medium_Phone_API_37.0`) y Nodo (`Nodo_Riego`, AVD creado en este Mac).
- **Para levantar la demo:** `cd ~/Dev/Inacap/AppIoT/RiegoIoT-App && scripts/demo-emuladores.sh`, y desde Claude Code correr `riego-broker.yaml`. Antes, cerrar Android Studio.
- **Cuentas de prueba:** en el Panel, `rodrigo` (operador) y `jenniffer` (observadora); en el Nodo, `nodo1`. Contraseña de prueba conocida por Rodrigo.
- **Aviso al profesor:** commit de entrega con `ENTREGA.md` y `Refs #1` (aparece en el issue #1).
- **Pendientes de Rodrigo:** ensayar en pareja con Jenniffer y enviar la tarea en el AAI (`.txt` del Escritorio). Emuladores cerrados; para la demo, `scripts/demo-emuladores.sh`.

## Para continuar (2026-11-18, después de las pruebas)

- **Hito 7 listo:** pruebas P1–P14 en el emulador, 14 de 14 pasan, con captura cada una y tabla en el README de RiegoIoT-App ([d26f4b2](https://github.com/rodrigocutinoa/RiegoIoT-App/commit/d26f4b2)).
- **El emulador ya no corre con `-read-only`:** la app, las cuentas (`rodrigo` operador, `jenniffer` observadora, contraseña de prueba conocida por Rodrigo) y el historial se conservan.
- **Siguiente:** el guion de la demostración (Hito 8, guía página 32). Después, enviar la tarea en el AAI con el `.txt` y avisar al profesor en el issue #1 que el Hito 7 está listo.

## Antes de las pruebas (sesión del 2026-11-18)

**El profesor dice que falta el Hito 7** (seguridad ISO/IEC 27400 y OT, pruebas P1–P14; guía, páginas 25 y 30–31).

- **Hecho:** tabla de medidas de seguridad y límites declarados en el README de RiegoIoT-App, y `usesCleartextTraffic="false"` ([65bffe3](https://github.com/rodrigocutinoa/RiegoIoT-App/commit/65bffe3)). Pruebas unitarias: PASS.
- **Siguiente:** pruebas P1–P14 en el emulador, con una captura cada una, y su tabla en el README. La adaptación a MQTT y bomba está en el `CLAUDE.md` de la app (fila del Hito 7). Después, el guion de la demo (Hito 8).
- **Seguir en la ventana de la app**, que es la que carga el MCP de hertzbench: `code ~/Dev/Inacap/AppIoT/RiegoIoT-App` y escribirle *«lee ../ProyectRiego/docs/RETOMAR.md y sigamos con las pruebas P1–P14»*.
- Primero hay que reinstalar la app y crear las cuentas de nuevo (el emulador corrió con `-read-only`). Eso mismo sirve para P8.

## Para continuar (sesión cerrada el 2026-11-17)

**Estado al cerrar:** emuladores apagados, hertzbench detenido y los dos repos sincronizados con GitHub (ProyectRiego `606bad5`, RiegoIoT-App `16cb050`). La app tiene los Hitos 0 a 6 y README con capturas. Faltan los Hitos 7 y 8, que se consultan con el profesor.

**Pendientes, en orden:**
1. Rodrigo: presionar **«Enviar tarea»** en el AAI con `~/Desktop/RiegoIoT-App_Gonzalez_Cutino.txt` (también hay un zip en el Escritorio).
2. Rodrigo, con el profesor: qué espera del Hito 7 (ISO/IEC 27400 y OT, pruebas P1–P14) y de la demostración (Hito 8); si espera un ESP32 emulado (en macOS no corre); confirmar que es en pareja con Jenniffer.
3. Revisar las respuestas del profesor en hertzbench #114, #115 y #116 y en el issue #1 de RiegoIoT-App (`gh issue view <n> -R Rixmerz/hertzbench --comments`).
4. Según lo que diga: Hito 7 (tabla de pruebas con capturas, medidas ISO/OT en el README) y guion de la demo.
5. Opcional: probar en el emulador el rechazo de comandos de más de 30 s (con `cifrar.ts` y esperar 31 s antes de `mqtt_publish`).

**Cómo levantar todo de nuevo:**

```bash
# Emulador (SIN -read-only: así la app, las cuentas y el historial se conservan)
~/Library/Android/sdk/emulator/emulator -avd Medium_Phone_API_37.0 &
# App
cd ~/Dev/Inacap/AppIoT/RiegoIoT-App
JAVA_HOME="/Applications/Android Studio.app/Contents/jbr/Contents/Home" ./gradlew installDebug
```

- En esta sesión el emulador corrió con `-read-only`, así que **al apagarlo se perdieron la app instalada, las cuentas y el historial**. Hay que reinstalar y crear las cuentas de nuevo. La primera queda como operador y la segunda como observador.
- **Código de vinculación de la demo: `123456`**, el mismo que usa el nodo simulado de `riego-mqtt.yaml`. Broker `10.0.2.2`, puerto `1883`.
- **Escenarios:** desde Claude Code, *«corre hertzbench/riego-mqtt.yaml»* (nodo simulado, para probar el Panel) o `riego-broker.yaml` (broker y monitor, para la app como Nodo). Los comandos cifrados para `mqtt_publish` se generan con `deno run hertzbench/cifrar.ts 123456 riego/cmd "CMD;bomba;ON"`.
- **El MCP usa el binario de hertzbench `7f5bd4ae`.** El repo de hertzbench ya está en `d5274ddc` (v0.4.1, con el arreglo del #109). Para usarlo: `hertzbench/preparar-mac.sh` y reiniciar VS Code.
- **Trucos del emulador** (detalle en el `CLAUDE.md` de la app):
  - No usar `uiautomator dump`, porque se cuelga; tocar por coordenadas a partir de capturas.
  - Escribir de a una letra con `adb shell input text`, porque el teclado se come caracteres.
  - Dos emuladores a la vez dejan al Mac sin memoria.
  - PBKDF2 tarda entre 10 y 15 s en el emulador, en el login y al conectar.

## Dónde quedamos

- **2026-11-16: se sigue en la MacBook Air M2 de 24 GB.** Está todo instalado: hertzbench (`7f5bd4ae`, MCP conectado), Android Studio con el SDK y el emulador `Medium_Phone_API_37.0` (Android 17, arm64). Los dos reportes ya se enviaron al profesor: [#109](https://github.com/Rixmerz/hertzbench/issues/109) y [#110](https://github.com/Rixmerz/hertzbench/issues/110), este último con la prueba MQTT desde el emulador por `10.0.2.2:1883` (PASS).
- **App creada (Hito 0):** [RiegoIoT-App](https://github.com/rodrigocutinoa/RiegoIoT-App), en `~/Dev/Inacap/AppIoT/RiegoIoT-App`, corre en el emulador. Para trabajar en la app, abrir VS Code en esa carpeta (`code ~/Dev/Inacap/AppIoT/RiegoIoT-App`); su `CLAUDE.md` tiene el estado.
- **Hito 0 terminado.** Rodrigo no tiene teléfono Android (solo iPhone) y el docente autorizó usar el emulador.
- **Hitos 1 y 2 escritos** (2026-11-16) en [RiegoIoT-App/docs/HITOS_1_2.md](https://github.com/rodrigocutinoa/RiegoIoT-App/blob/main/docs/HITOS_1_2.md). Decisiones aprobadas: Paho, una app con roles Nodo y Panel, mensajes `ESTADO;bomba;ON` con `riego/ack`.
- **2026-11-17: Hito 3 funcionando** en RiegoIoT-App. Los pendientes del profesor (issue #1) están en el `CLAUDE.md` de la app, en orden.
- **2026-11-17: Hitos 5 y 6, punto 4 y README listos** en RiegoIoT-App.
- **Hito 4 listo** (AES-GCM con código de vinculación `123456` en la demo; `hertzbench/cifrar.ts` cifra mensajes para `mqtt_publish`).
- **Siguiente paso:** consultar con el profesor los Hitos 7 y 8 (ISO/IEC 27400 y OT, pruebas P1–P14, demostración) y si espera un ESP32 emulado. Rodrigo debe presionar «Enviar tarea» en el AAI. Reportes del 2026-11-17 enviados: hertzbench #114, #115 y #116, y respuesta en el issue #1 de RiegoIoT-App. Rodrigo debe presionar «Enviar tarea» en el AAI y aclarar con el profesor que es en pareja y si espera un ESP32 emulado.

Lo que sigue es de la sesión del 2026-11-13:


- **hertzbench funciona en la MacBook Air M2 de 16 GB** (Mac14,2, SSD de 256 GB, macOS 27.0.1). No es la M2 de 24 GB de las notas de equipos. Se compiló desde el código fuente (commit `19847355`) y quedó registrado como MCP en Claude Code.
- **El puente MQTT está probado.** El escenario [hertzbench/riego-mqtt.yaml](../hertzbench/riego-mqtt.yaml) tiene un broker simulado, un nodo de riego simulado y el puente en `127.0.0.1:1883`. Se probó con mosquitto desde el Mac en los dos sentidos: PASS.
- **Hay dos reportes para el profesor, sin enviar,** en [hertzbench/reportes/](../hertzbench/reportes/):
  1. Un error de compilación con el Deno de Homebrew.
  2. La prueba del puente MQTT en macOS. Le falta la parte del emulador Android, que es lo que pidió el profesor en el #57.
- **Aún no hay código Android.** El repo de la app (`RiegoIoT-App`) no está creado.
- **Android Studio se instaló en la M2 de 16 GB, pero ese Mac ya no se usa.** En el Mac nuevo lo instala `preparar-mac.sh`; después falta abrirlo para descargar el SDK y crear el emulador.

## 0. Retomar en otro Mac

**La MacBook Air M2 de 16 GB ya no se usa** (2026-11-13). Lo que se hizo ahí quedó en git; en el Mac nuevo hay que volver a preparar lo que no vive en el repo: el binario de hertzbench, Deno, mosquitto y Android Studio con su SDK.

```bash
# 1. Repo y guía del profesor
git clone https://github.com/rodrigocutinoa/ProyectRiego.git ~/Dev/Inacap/AppIoT/ProyectRiego
cd ~/Dev/Inacap/AppIoT/ProyectRiego
# copiar la guía del profesor a _Document/ (no se sube)

# 2. Todo lo demás en un paso: Deno, mosquitto, hertzbench (clonar, compilar,
#    enlazar en ~/.local/bin), prueba del puente MQTT y Android Studio
hertzbench/preparar-mac.sh

# 3. Abrir el proyecto
code ~/Dev/Inacap/AppIoT/ProyectRiego
```

- **El MCP se carga solo.** El archivo [.mcp.json](../.mcp.json) del repo registra `hertzbench mcp --workspace .`. Al abrir Claude Code en la carpeta, hay que aprobar el servidor `hertzbench` la primera vez. Para comprobarlo se usa `/mcp`. Solo funciona si `hertzbench` está en el PATH, lo que deja listo el paso 2.
- **Android Studio:** se abre una vez (`open -a "Android Studio"`), se elige el asistente **Standard** y se aceptan las licencias, para descargar el SDK (unos 3 GB). Después se crea un solo emulador arm64.
- **Primer mensaje a Claude Code:** *"lee docs/RETOMAR.md y sigamos"*.
- **El script se puede repetir.** Sirve para Apple Silicon e Intel: actualiza hertzbench y vuelve a compilar. `SIN_ANDROID_STUDIO=1` omite Android Studio. Si `~/.local/bin` no está en el PATH, el script avisa cómo agregarlo.
- **Si algo falla,** el log queda en `hertzbench/logs/preparar_<fecha>.log` y los de la prueba del puente en `hertzbench/logs/<fecha>/`. La carpeta `logs/` no se sube porque tiene rutas locales. Con esos logs se escribe el reporte en `hertzbench/reportes/`, en el mismo formato de los que ya están.
- **Un Mac Intel** usaría `hertzbench-macos-x64`, que la comunidad todavía no ha probado. Si funciona, vale la pena reportarlo.
- **Para enviar los reportes a hertzbench** hace falta `gh` con sesión iniciada (`brew install gh && gh auth login`).
- **Para probar el puente a mano:** `hertzbench/probar-puente.sh [escenario] [segundos]`.

## 1. Decisiones

| # | Decisión | Estado |
|---|---|---|
| 1 | Descargar hertzbench y registrarlo como MCP | **Hecho** (2026-11-13), compilado desde el código fuente |
| 2 | Nodo de riego: rol de la app o ESP32 simulado | Rol de la app (el ESP32 en Mac no está probado, issue #54). Mientras no exista la app, el nodo es scripted en `riego-mqtt.yaml` |
| 3 | Dónde va el código Android | Repo aparte, **`RiegoIoT-App`**, de la pareja (Jenniffer y Rodrigo; la EVA2 es en pareja, confirmado el 2026-11-17). ProyectRiego queda como repo común |
| 4 | Quién instala Android Studio | `preparar-mac.sh` en cualquier Mac; ustedes en la ASUS |

**Repo de la app (cuando se cree):**
- Proyecto en la raíz del repo, con minSdk 26, Kotlin DSL y Compose.
- Un `.mcp.json` con `"command": "hertzbench", "args": ["mcp", "--workspace", "."]`. Así Claude Code carga hertzbench solo en cualquier Mac que tenga `hertzbench` en el PATH.
- La app se conecta a `tcp://10.0.2.2:1883` desde el emulador.

## 2. Pendiente: OpenSSH en Windows

Al instalar el servidor OpenSSH con `Add-WindowsCapability` apareció el error **`0x800f0950`**: Windows no pudo descargar la función desde Windows Update, así que el servicio `sshd` no quedó instalado.

**Solución recomendada** (PowerShell como administrador):

```powershell
winget install --id Microsoft.OpenSSH.Preview -e
# cerrar y volver a abrir PowerShell como administrador
Start-Service sshd
Set-Service sshd -StartupType Automatic
New-NetFirewallRule -Name sshd -DisplayName "OpenSSH Server" -Enabled True -Direction Inbound -Protocol TCP -Action Allow -LocalPort 22
```

**Alternativas:**
- Configuración → Sistema → Características opcionales → "Servidor OpenSSH".
- Reiniciar el equipo y terminar las actualizaciones pendientes.
- En un equipo con WSUS, poner `RepairContentServerSource = 2` en `HKLM\SOFTWARE\Policies\Microsoft\Windows\Servicing`.

**Llave SSH:** si el usuario de Windows es administrador, la llave pública va en `C:\ProgramData\ssh\administrators_authorized_keys`, con permisos solo para Administradores y SYSTEM.

## 3. Pendiente: conectarse directo a la máquina virtual

Hoy la máquina virtual está en la red NAT de VMware del equipo anfitrión. Desde el Mac no hay ruta hacia ella, así que solo se llega pasando por ese equipo. Hay tres opciones:

1. **Instalar Tailscale dentro de la máquina virtual** con la misma cuenta. Es la opción recomendada: tendría su propia IP `100.x` desde cualquier red.
2. **Poner la red de la máquina virtual en modo puente (bridged)**, para que reciba una IP de la red local. Solo funciona desde la misma red.
3. **Que el anfitrión anuncie la subred de VMware** con `--advertise-routes`. El tráfico seguiría pasando por el anfitrión.

**Falta confirmar:**
- ¿La máquina virtual es el Windows donde falló OpenSSH?
- ¿Qué usuario tiene?
- ¿Qué IP queda una vez conectada?

Después de eso: instalar `sshd` en la máquina virtual, copiar la llave pública y agregar un alias en `~/.ssh/config`.

## 4. Notas de equipos

- **Requisitos de Android Studio y equipos:** están en EVA2_AVANCE.md, sección 5.
- **ASUS UX8402Z:**
  - Revisar si tiene RTX 3050 Ti o solo Iris Xe: Administrador de tareas → Rendimiento → GPU. El mínimo oficial para el emulador es una GPU con 4 GB de VRAM.
  - Revisar que diga "Virtualización: Habilitado" en Administrador de tareas → Rendimiento → CPU.
- **Una M2 con 16 GB de RAM y 256 GB de SSD sirve,** con un solo emulador más un teléfono físico. Dos emuladores a la vez la dejan sin RAM. Conviene:
  - Darle 2 GB de RAM al emulador.
  - Poner `org.gradle.jvmargs=-Xmx2g`.
  - Instalar una sola imagen del sistema.
  - Mantener al menos 30 GB libres.

## 5. Orden sugerido para la próxima sesión

1. En el Mac nuevo, seguir la sección 0.
2. ~~Instalar hertzbench y registrar el MCP.~~ Hecho el 2026-11-13.
3. ~~Crear un escenario con un broker MQTT simulado y el puente expuesto en `1883`.~~ Hecho el 2026-11-13: [hertzbench/riego-mqtt.yaml](../hertzbench/riego-mqtt.yaml).
4. ~~Terminar de preparar Android Studio y crear el emulador.~~ Hecho el 2026-11-16 en la M2 de 24 GB.
5. ~~Confirmar el nombre `RiegoIoT-App`, crear el repo y el proyecto con su `.mcp.json`.~~ Hecho el 2026-11-16.
6. Implementar el login y la notificación cuando el riego se enciende o se apaga. Probar en el emulador por `10.0.2.2:1883` con `riego-mqtt.yaml` corriendo.
7. ~~Completar y enviar los dos reportes a hertzbench.~~ Enviados el 2026-11-16: #109 y #110.
8. Resolver OpenSSH y el acceso directo a la máquina virtual (secciones 2 y 3), si siguen haciendo falta.
