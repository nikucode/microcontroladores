# Firmware final — ESP32 clásico

Esta carpeta conserva la revisión utilizada para la demostración física del 2 de diciembre de 2026. Los cuatro archivos del sketch fueron copiados sin modificar desde el respaldo local `handsense_demo47`.

## Hardware objetivo

- ESP32 DevKit de 30 pines con ESP-WROOM-32.
- Flexivo: GPIO34.
- FSR: GPIO35.
- LED verde: GPIO25.
- LED rojo: GPIO26.
- Buzzer activo opcional: GPIO27 mediante etapa de accionamiento.

## Compilación

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 handsense_demo47
```

## Comandos serie

| Comando | Acción |
|---|---|
| `r` | Capturar reposo |
| `p` | Capturar pinza después del reposo |
| `v` | Mostrar calibración activa |
| `u` | Recuperar referencias válidas desde NVS |
| `b` | Borrar calibración NVS |
| `a` / `d` | Habilitar / deshabilitar buzzer |
| `t` / `l` | Probar pulso corto / largo |

El buzzer comienza deshabilitado deliberadamente. La demostración académica final utilizó como actuadores evaluables los dos LEDs.

## Alcance

Esta revisión transmite telemetría por puerto serie a 115200 bit/s. No inicia BLE. La etapa BLE se conserva en `../xiao_integrado/` y en la aplicación Flutter.
