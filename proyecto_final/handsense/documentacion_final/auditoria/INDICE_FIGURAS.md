# Índice razonado de figuras y registros

## Selección principal para el informe

| Archivo | Fuente primaria y tiempo | Pie de figura propuesto | Qué demuestra / límite | Sección sugerida |
|---|---|---|---|---|
| `figuras/01_xiao_protoboard_24nov.jpeg` | Fotografía original, 24 nov. | **Montaje experimental de HandSense con XIAO ESP32-C3.** La protoboard permitió integrar sensores y actuadores antes de la fabricación del guante. | Existencia y etapa de desarrollo; no demuestra continuidad por sí sola. | Implementación histórica |
| `figuras/02_ble_nrfconnect_ping_ack_25nov.jpeg` | Captura original, 25 nov. | **Validación física del canal BLE.** nRF Connect muestra la respuesta `HS1,A,PING,OK` enviada por el XIAO ante un comando de la aplicación cliente. | Comunicación física bidireccional; no valida sensores. | Comunicación inalámbrica |
| `figuras/03_flutter_ping_confirmado_25nov.png` | `registros/flutter_ble_v44_25nov.mp4`, 02:16.796 | **Comprobación BLE desde la aplicación Android propia.** La interfaz confirma la recepción del ACK de PING. | App Flutter conectada; captura histórica V4.4. | Aplicación Android |
| `figuras/04_flutter_reset_confirmado_25nov.png` | mismo video, 02:51.000 | **Comando RESET confirmado por la aplicación.** | Acredita ACK visible, no persistencia tras corte de energía. | Aplicación Android |
| `figuras/05_xiao_leds_activos_26nov.png` | `registros/xiao_montaje_funcional_26nov.mp4`, 00:05.058 | **Respuesta visual del montaje XIAO durante una prueba de banco.** | LEDs activos; la grabación usa una LDR como sustitución temporal del FSR. | Pruebas físicas previas |
| `figuras/06_guante_pinza_27nov.jpeg` | Fotografía original, 27 nov. | **Prototipo vestible durante la ejecución de la pinza pulgar–índice.** Se observan el sensor flexivo, indicadores y buzzer integrados al guante. | Fabricación y ergonomía preliminar; no valida electrónicamente toda la integración. | Fabricación del prototipo |
| `figuras/07_esp32_clasico_montaje_1708.jpeg` | Fotografía original, 2 dic. 17:08 | **Reconstrucción de HandSense con ESP32 clásico de 30 pines.** | Placa y protoboard reales; no prueba función por sí sola. | Recuperación del sistema |
| `figuras/10_buzzer_activo_transistor_diodo.jpeg` | Fotografía original, 2 dic. 20:44 | **Etapa de accionamiento del buzzer activo.** Se distinguen buzzer, transistor, diodo y resistencia de control. | Acredita montaje de driver; no demuestra sonido ni modelo exacto. | Actuadores y protección |
| `figuras/12_esp32_live_t004.png` | `registros/esp32_clasico_final_02dic.mp4`, 00:04.000 | **Validación simultánea del montaje y dashboard.** La señal del FSR cambia en HandSense Live mientras se manipula el sensor físico. | Integración física por USB; no es BLE. | Resultados finales |
| `figuras/12_esp32_live_t016.png` | mismo video, 00:16.000 | **Reconocimiento de gestos en la reconstrucción final.** HandSense Live muestra tres gestos completos y las dos señales crudas. | Conteo observable durante sesión; no es estudio de exactitud. | Resultados finales |
| `figuras/12_esp32_live_t040.png` | mismo video, 00:40.000 | **Activación simultánea de los dos actuadores visuales.** LED verde y LED rojo se observan encendidos durante la prueba. | Acredita dos salidas visuales físicas. | Funcionamiento mínimo |
| `figuras/16_handsense_live_captura_t004.png` | `registros/handsense_live_screen_02dic.mp4`, 00:04.000 | **Dashboard HandSense Live.** Se muestran conexión por USB, cuentas ADC de ambos canales, gráfica de las últimas 120 muestras y cuatro gestos completos. | Evidencia clara del dashboard; FSR en extremo alto y sin comparación instrumental. | Aplicación/resultados |

## Recursos complementarios

- `figuras/08_esp32_clasico_montaje_1916.jpeg`: segunda vista del montaje reconstruido.
- `figuras/09_buzzer_activo_montaje_general.jpeg` y `11_buzzer_activo_detalle.jpeg`: contexto adicional de la etapa del buzzer.
- `figuras/12_esp32_live_t052.png`: cierre del video; tiene poco valor visual por el movimiento de cámara.
- `registros/esp32_clasico_final_02dic.mp4`: fuente primaria principal de la reconstrucción.
- `registros/flutter_ble_v44_25nov.mp4`: fuente primaria de la app Flutter; mezcla demostración y conexión real, por lo que cada fragmento debe rotularse.
- `registros/xiao_montaje_funcional_26nov.mp4`: fuente física XIAO; usa LDR temporalmente.

## Recomendación de uso

No colocar más de una vista general por etapa. Priorizar: BLE `02`, guante `06`, integración final `12_t004`, LEDs `12_t040` y dashboard claro `16`. Las demás imágenes deben permanecer como respaldo para no saturar el informe ni el afiche.
