# HandSense — informe incremental de evidencias para cierre académico

Fecha de corte: 2 de diciembre de 2026. Este documento integra el cierre del 26 de noviembre con la reconstrucción realizada con ESP32 clásico. No reemplaza el informe LaTeX ni modifica los originales.

## 1. Conclusión ejecutiva

HandSense conserva tres etapas demostrables y complementarias:

1. **XIAO ESP32-C3 + Flutter/BLE (24–26 de noviembre):** se acreditó enlace BLE físico, descubrimiento GATT, `PING/ACK`, conexión desde la aplicación Flutter y confirmaciones de `PING` y `RESET` mostradas por la interfaz. El video del montaje muestra sensores/LEDs/buzzer, pero en esa toma el segundo sensor era una LDR usada temporalmente en lugar del FSR.
2. **Guante y fabricación (27 de noviembre):** fotografías auténticas acreditan fabricación del guante, colocación de sensores, LEDs y buzzer, además de iteraciones de placa soldada. No constituyen por sí solas una prueba eléctrica reproducible.
3. **ESP32 clásico + HandSense Live (2 de diciembre):** el video `registros/esp32_clasico_final_02dic.mp4` muestra simultáneamente el montaje, respuesta de los dos canales analógicos, control visual de dos LEDs y datos físicos en tiempo real por USB/serie. HandSense Live alcanza cuatro gestos completos en la grabación. Esta etapa recupera la finalidad funcional, pero no es inalámbrica.

Con estas evidencias se pueden acreditar con buen fundamento la adquisición de dos señales analógicas, el procesamiento y reconocimiento de gestos, la modularidad del software, los dos actuadores visuales, la trazabilidad de planificación y dos soluciones de visualización: Flutter/BLE en la etapa XIAO y HandSense Live/USB en el cierre ESP32 clásico.

Siguen pendientes una comparación ADC–multímetro con pares trazables, un ciclo documentado de desconexión y recuperación NVS, y una demostración BLE integrada con el montaje final del 2 de diciembre.

## 2. Configuraciones técnicas recuperadas

### 2.1 XIAO ESP32-C3

- Entradas: GPIO3/D1 (flexivo) y GPIO4/D2 (contacto).
- Actuadores históricos: GPIO6/D4 y GPIO7/D5 para LEDs; GPIO5/D3 reservado para buzzer.
- ADC: resolución de 12 bits, atenuación de 11 dB por canal, lectura cruda y `analogReadMilliVolts()`.
- Comunicación: BLE GATT HS1 con servicio `6c7a0001-...`, notificaciones de eventos/telemetría y característica de control.
- Persistencia: `Preferences`/NVS guarda cuatro referencias, versión y checksum, y verifica la escritura mediante relectura.

Fuentes: `firmware/xiao_integrado/` y `firmware/flutter_ble/`.

### 2.2 ESP32 clásico de 30 pines (ESP-WROOM-32)

- GPIO34: sensor flexivo (ADC1).
- GPIO35: FSR (ADC1).
- GPIO25: LED de flexión.
- GPIO26: LED de contacto.
- GPIO27: buzzer activo; el firmware lo mantiene apagado hasta habilitación explícita.
- ADC: 12 bits, 11 dB, cinco lecturas por ciclo, mediana inicial y filtro mediano de ventana 21.
- Calibración: 100 muestras de reposo y pinza; mediana, percentiles 10/90, validación de estabilidad y rango; persistencia NVS con versión 2 y checksum.
- Detección: histéresis independiente para flexión y contacto, máquina de estados, timeout de 8 s, conteo de gestos completos e incompletos y abstención ante señal no evaluable.
- Salida final: telemetría por puerto serie a 115200 bit/s, consumida por `handsense_live_pruebas.py` y mostrada localmente en `127.0.0.1:8765`.

Fuente: `firmware/handsense_demo47.ino` y cabeceras asociadas.

## 3. ADC y medición instrumental

### Acreditado

- Ambos firmwares configuran 12 bits mediante `analogReadResolution(12)`.
- Ambos configuran atenuación de 11 dB por canal con `analogSetPinAttenuation(...)`.
- Se registran cuentas crudas y milivoltios mediante `analogReadMilliVolts()`.
- El ESP32 clásico utiliza GPIO34 y GPIO35, ambos de ADC1; esto evita el conflicto conocido entre ADC2 y Wi-Fi.
- Existen filtrado, calibración de dos puntos, normalización e histéresis en código.
- `final.mp4` y la grabación de pantalla muestran variación física en tiempo real de ambos canales, con escala cruda 0–4095.

### Equivalencia con ADCON0/ADCON1

`ADCON0` y `ADCON1` son registros propios de la arquitectura PIC usada en el curso; no existen con esos nombres en ESP32. En HandSense la selección de canal se realiza por GPIO, el ancho se configura con `analogReadResolution(12)` y la atenuación por canal con `analogSetPinAttenuation(..., ADC_11db)`. Es una configuración funcional del periférico mediante la API oficial Arduino-ESP32, **no acceso directo a registros**.

La documentación oficial de Espressif indica que, en ESP32 clásico, 12 bits corresponden a 0–4095 y 11 dB permite aproximadamente 150–3100 mV. `analogReadMilliVolts()` entrega una conversión calibrada por el sistema, pero sigue siendo una lectura del mismo ADC y no sustituye un instrumento externo.

Referencias oficiales:

- https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html
- https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/adc/index.html
- https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/adc/adc_oneshot.html

### Pendiente

Las fotografías y videos históricos del multímetro no identifican simultáneamente nodo, condición, unidad y lectura del ESP32. `documentos/mediciones_26nov.csv` conserva la plantilla vacía. Por tanto, no hay pares trazables suficientes para calcular error instrumental.

Prueba mínima: para GPIO34 y GPIO35, registrar en una sola toma el estado estable, `analogReadMilliVolts()` y el voltaje DC del multímetro entre el mismo nodo y GND. Repetir al menos en reposo y activación. Calcular `|V_ADC - V_DMM|` y, cuando `V_DMM != 0`, `100·|V_ADC - V_DMM|/|V_DMM|`.

## 4. Persistencia de calibración

### Acreditado por implementación

En ambas generaciones se implementa almacenamiento NVS mediante `Preferences`, claves de reposo/pinza para los dos sensores, versión y checksum. La escritura se considera válida solo si las claves se vuelven a leer y coinciden. El firmware del 2 de diciembre agrega el comando `u` para recuperar referencias guardadas.

### No acreditado físicamente

No se encontró un video o log continuo que muestre: calibrar → desconectar alimentación → reconectar → recuperar exactamente las mismas referencias. `RESET/ACK` de Flutter es un reinicio de sesión, no una prueba de persistencia tras pérdida de energía. Las referencias `{{1329,1170},{0,4095}}` del firmware final son un respaldo histórico incorporado en código y tampoco prueban NVS.

## 5. Comunicación y aplicaciones

### Flutter/BLE con XIAO

- `figuras/02_ble_nrfconnect_ping_ack_25nov.jpeg`: comunicación física bidireccional `HS1,C,PING` → `HS1,A,PING,OK`.
- `figuras/03_flutter_ping_confirmado_25nov.png`: la aplicación propia confirma PING.
- `figuras/04_flutter_reset_confirmado_25nov.png`: la aplicación muestra RESET confirmado; no demuestra por sí sola persistencia ni efecto eléctrico.
- `registros/flutter_ble_v44_25nov.mp4`: fuente primaria que separa modo demo de conexión real y muestra señal no evaluable, PING y RESET.
- El código Flutter busca el UUID del servicio, no un modelo particular de placa. El contrato HS1 es portable al ESP32 clásico si el firmware vuelve a anunciar los mismos UUID.
- Estado de software documentado en `firmware/flutter_ble/README.md`: análisis estático sin observaciones, 26/26 pruebas, APK de depuración compilada e instalada.

### HandSense Live con ESP32 clásico

`handsense_live_pruebas.py` no usa Bluetooth: abre el puerto serie, interpreta telemetría y publica una interfaz web local. La evidencia del 2 de diciembre muestra señales crudas, porcentajes normalizados, LEDs lógicos y conteos en tiempo real. Debe presentarse como **dashboard local por USB**, no como continuidad de BLE.

## 6. Reconstrucción del 2 de diciembre

Cambios recuperados frente al XIAO integrado:

- Migración de GPIO3/4/6/7/5 a GPIO34/35/25/26/27.
- Conservación de ADC a 12 bits y 11 dB.
- Aumento del filtro de 5 a 21 muestras y de calibración de 50 a 100 muestras.
- Separación de LEDs por estado físico: flexión y contacto, en vez de resultado válido/incompleto.
- Umbrales e histéresis independientes para ambos canales.
- Timeout ampliado a 8 s.
- Buzzer activo implementado y protegido por habilitación manual; las fotografías muestran transistor y diodo en la etapa de accionamiento.
- BLE omitido en `demo47`; sustitución por telemetría serie y HandSense Live para cerrar la demostración en pocas horas.

La decisión central fue priorizar una integración física reproducible de dos sensores, dos actuadores visuales, reconocimiento de la pinza y visualización en vivo, conservando separadamente la evidencia BLE histórica.

## 7. Planificación, costos y trazabilidad

El historial Git registra desarrollo desde octubre y noviembre, incluida adquisición Wokwi, detector, Flutter, BLE, dashboard y documentación. `documentos/Plan_original.csv` y `documentos/Gantt_actualizado.csv` permiten comparar planificación inicial con resultados hasta el 26 de noviembre. Para el informe debe agregarse una entrada del 2 de diciembre: cambio de placa, reasignación de GPIO, diagnóstico, calibración, integración serie, HandSense Live y validación audiovisual.

Los únicos precios numéricos recuperados son cotizaciones históricas no confirmadas: XIAO $5.400 CLP, flexivo $5.600 CLP y FSR402 $1.865 CLP. No se localizaron boletas ni precios efectivos del ESP32 clásico, protoboard, LEDs, resistencias o materiales reutilizados. `COSTOS.csv` conserva esta separación.

## 8. Cambios recomendados para el informe LaTeX

1. Añadir una subsección “Recuperación con ESP32 clásico — 2 de diciembre”.
2. Sustituir cualquier afirmación de integración final fallida por una cronología: BLE/Flutter acreditado con XIAO; integración física final recuperada con ESP32 clásico y dashboard USB.
3. Actualizar pines y filtros en una tabla comparativa XIAO/ESP32 clásico.
4. Incorporar `final.mp4` como resultado físico: dos canales, dos LEDs, conteo y dashboard simultáneos.
5. Mantener la comparación instrumental como pendiente hasta obtener pares ADC–DMM.
6. Describir NVS como implementada y verificada por relectura inmediata, pero no validada tras ciclo de energía.
7. No afirmar fuerza en newtons, ángulo articular, exactitud clínica ni beneficio terapéutico.
8. Actualizar la bitácora y el Gantt con la recuperación del 2 de diciembre.

## 9. Cambios recomendados para el afiche

- Panel central: diagrama final `flexivo GPIO34 + FSR GPIO35 → ADC1 12 bits/11 dB → filtrado/calibración → detector → LEDs GPIO25/26 → HandSense Live por USB`.
- Ala derecha: fotograma `12_esp32_live_t004.png` o `t016.png` y captura clara `16_handsense_live_captura_t004.png`.
- Comunicación: un recuadro histórico separado con `02_ble_nrfconnect_ping_ack_25nov.jpeg`, rotulado “BLE bidireccional comprobado con XIAO”.
- Resultados: “4 gestos completos observables en la grabación del cierre”; indicar que los 14/16 incompletos son contadores acumulados de esa sesión, no un estudio de desempeño.
- No completar la tabla de error hasta efectuar la medición ADC–DMM trazable.
- Mantener los 10 cm inferiores del panel central libres para el prototipo.

## 10. Límites de la evidencia

- Los fotogramas prueban estados visibles, no continuidad eléctrica completa.
- La gráfica del FSR alcanza 0 y 4095 en la grabación; acredita respuesta y transmisión, pero requiere revisar rango útil antes de interpretar calidad metrológica.
- El video XIAO funcional usa una LDR como sustitución temporal del FSR.
- El montaje final del 2 de diciembre no demuestra BLE.
- No se encontró validación instrumental ni ciclo completo de energía/NVS.
- No se asigna calificación: la matriz solo relaciona requisitos con evidencia.
