# HandSense Live

Dashboard local utilizado durante la reconstrucción con ESP32 clásico. Lee la salida serie del firmware, publica un servidor HTTP local y grafica las últimas 120 muestras.

No usa Bluetooth, Internet, base de datos ni paquetes externos de Python.

```bash
python3 handsense_live_pruebas.py /dev/ttyUSB0
```

Abrir <http://127.0.0.1:8765>. El usuario debe tener permiso de lectura sobre el puerto serie. En algunas placas el dispositivo puede aparecer como `/dev/ttyACM0`.

La interfaz muestra cuentas ADC y porcentajes relativos a la calibración. No presenta fuerza, ángulo ni exactitud clínica.
