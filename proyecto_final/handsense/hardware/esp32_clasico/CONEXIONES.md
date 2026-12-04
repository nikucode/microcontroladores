# Conexiones — reconstrucción con ESP32 clásico

| Señal | Conexión |
|---|---|
| Flexivo | 3,3 V → 47 kΩ → nodo GPIO34 → sensor flexivo → GND |
| FSR | 3,3 V → FSR → nodo GPIO35 → 10 kΩ → GND |
| LED verde | GPIO25 → resistencia serie → ánodo; cátodo → GND |
| LED rojo | GPIO26 → resistencia serie → ánodo; cátodo → GND |
| Alimentación | USB de datos a la placa; rieles de 3,3 V y GND común |

GPIO34 y GPIO35 son entradas únicamente y no disponen de resistencias internas de pull-up/pull-down: los divisores externos son parte necesaria del circuito.

El buzzer activo fue una etapa opcional en GPIO27 con transistor y protección. El cierre académico evaluable se documenta con dos actuadores visuales, por lo que no se debe conectar el buzzer directamente al GPIO ni asumir que forma parte de toda reproducción.

Antes de alimentar: verificar polaridad de LEDs, valor de resistencias, continuidad de GND y ausencia de puentes accidentales entre 3,3 V y GND.
