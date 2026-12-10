# D2Lens — Español

Diagnóstico K-line sin conexión para Discovery 2 Td5 con ESP32 y TJA1021: ECU del motor, SLABS, BCU y sensor inercial opcional.

[![Invítame a un café con PayPal](https://img.shields.io/badge/Inv%C3%ADtame%20a%20un%20caf%C3%A9-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Capturas de pantalla

<p align="center"><img src="screenshots/landscape-ecu.png" alt="Vista horizontal: cuentarrevoluciones, velocímetro y recuadros del motor" width="760"></p>

<p align="center"><img src="screenshots/connect.png" alt="Pestaña Conectar" width="160"> <img src="screenshots/gauges-ecu.png" alt="Indicadores del motor" width="160"> <img src="screenshots/faults.png" alt="Pestaña Averías" width="160"> <img src="screenshots/diagnostics.png" alt="Pestaña Diagnóstico" width="160"> <img src="screenshots/attitude.png" alt="Pestaña Inclinación" width="160"></p>

<p align="center"><sub>Capturas hechas con datos simulados, no en un vehículo real.</sub></p>

## Inicio

Instale PlatformIO y configure una contraseña WiFi personal en `src/config.h`. Compile con `pio run` y cargue por USB con `pio run --target upload`. Conéctese a **D2LENS** y abra **http://192.168.4.1**. Cambie la contraseña distribuida **change-me-d2lens** antes del uso.

Seleccione Español en el menú Idioma de la pestaña Conectar o utilice `?lang=es`. El navegador recuerda la selección. Página, mensajes, estados, averías y confirmaciones funcionan sin internet. Para la consola serie, configure `TD5_LOG_LANGUAGE=4` en `platformio.ini` y recompile.

## Uso

Dé el contacto y seleccione una centralita a la vez. SLABS requiere el vehículo parado y puede necesitar quitar y dar el contacto después de moverse. El modo desarrollador habilita BCU y operaciones sobre el vehículo. Los actuadores requieren confirmación, motor parado y contacto dado. Este modo no es una contraseña adicional.

Las lecturas BCU son datos brutos. Los ajustes se agrupan por función. Sus valores no se pueden determinar mientras se desconozca su correspondencia con los bytes. Los nombres de actuadores y las interpretaciones de bits requieren verificación. La exportación conserva datos originales y una copia de textos traducidos. Tras un SecurityAccess fallido debe solicitar otro intento explícitamente.

Las exportaciones de configuración utilizan el esquema de catálogo versión 2, con identificadores semánticos `id` en lugar de números de posición `slot`. Las etiquetas están traducidas y agrupadas por función; la correspondencia de bytes y los valores actuales siguen sin confirmar.

La IMU utiliza GPIO1/GPIO3 y desactiva la consola serie. Activarla o desactivarla reinicia la placa. Calibre con el vehículo parado y en llano. Los colores de pantalla no representan límites de conducción segura. La pestaña Inclinación solo aparece cuando el sensor responde; el límite mostrado es de 45° en cabeceo y balanceo.

La pestaña Conectar está siempre disponible (centralita, Desconectar, modo desarrollador). Relojes muestra dos relojes y cuatro recuadros por grupo; Averías se enciende en ámbar con el número de averías leídas. En horizontal, los grupos quedan a la izquierda y las pestañas a la derecha.

## Desarrollo y licencia

Genere traducciones con `python3 tools/generate_i18n.py`. Compruebe con `bash test/host/run.sh`, después `npm ci` y `npm test`. Código original bajo GPL-3.0-only; atribuciones y condiciones de datos en `NOTICE.md`. Pines, actualización del firmware y detalles en el [README principal](../README.md).

## Algoritmo seed-to-key BCU

D2Lens incluye el algoritmo seed-to-key BCU, **actualmente en fase de pruebas**. Calcular la clave no confirma el acceso: la BCU debe devolver una respuesta `67 02` válida. La [descripción detallada](BCU_SEED_KEY.es.md) explica constantes, rotaciones, casos especiales, orden de bytes y ejemplos.

## Proyecto de hardware

El proyecto KiCad está en [hardware/](../hardware/). Copyright del hardware: **2026 Vittorio Colao**. La licencia original **CERN-OHL-S-2.0** se conserva en [hardware/LICENSE](../hardware/LICENSE), separada de la licencia del firmware. Consulte [hardware/LEGGIMI.md](../hardware/LEGGIMI.md) para la documentación y las condiciones originales CC-BY-SA-4.0 de la huella ESP32.

## Apoyar el proyecto

D2Lens es gratuito y se desarrolla en el tiempo libre. Si te ha ayudado con tu Discovery, puedes invitarme a un café:

[![Invítame a un café con PayPal](https://img.shields.io/badge/Inv%C3%ADtame%20a%20un%20caf%C3%A9-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)
