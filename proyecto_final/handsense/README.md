# HandSense — Movimiento con sentido

HandSense es un sistema experimental para reconocer y registrar la pinza pulgar–índice mediante la combinación de un sensor flexivo y un sensor de contacto FSR. El proyecto explora su uso como apoyo potencial para ejercicios de mano: no es un dispositivo médico, no mide fuerza ni ángulo y no cuenta con validación clínica.

![Secuencia ilustrada de la pinza pulgar–índice con la mano izquierda](evidencias_publicacion/secuencia_pinza_izquierda.png)

## Contexto académico

| | |
|---|---|
| Universidad | Universidad Andrés Bello |
| Facultad | Facultad de Ingeniería |
| Carrera | Ingeniería en Automatización y Robótica |
| Asignatura | Microcontroladores |
| NRC | 7912 |
| Integrantes | Alex Díaz Canales y María José Córdova |
| Semestre | 2026-20 |

## Problema y propuesta

Doblar el índice no basta para afirmar que ocurrió una pinza: también debe existir contacto con el pulgar y luego una liberación. HandSense fusiona ambas señales para distinguir una secuencia completa de intentos incompletos o señales no evaluables.

```text
reposo → flexión → contacto → liberación → reposo
```

El detector usa calibración individual, filtrado, histéresis y una máquina de estados. La fusión reduce los conteos falsos que produciría observar solamente la flexión.

## Evolución del proyecto

### Etapa inicial — XIAO ESP32-C3

- Diseño y fabricación de un guante experimental.
- Firmware modular para adquisición, calibración, memoria NVS y reconocimiento de gestos.
- Simulaciones Wokwi y pruebas automatizadas de la lógica.
- Aplicación Android propia desarrollada en Flutter.
- Comunicación BLE bidireccional mediante el protocolo GATT HS1.
- `PING/ACK`, conexión, reconexión y comandos desde la aplicación comprobados físicamente.

![Prototipo vestible durante la pinza](evidencias_publicacion/guante_experimental.jpeg)

![Respuesta PING/ACK mediante BLE con el XIAO](evidencias_publicacion/ble_ping_ack_xiao.jpeg)

### Reconstrucción final — ESP32 clásico

El 2 de diciembre fue necesario reemplazar el XIAO por un ESP32 clásico de 30 pines y reconstruir el montaje en pocas horas. Se reasignaron los GPIO, se adaptó el firmware y se recuperaron:

- adquisición física del flexivo y del FSR;
- filtrado, calibración e histéresis;
- reconocimiento de gestos completos e incompletos;
- LED verde para flexión y LED rojo para contacto;
- visualización en tiempo real mediante HandSense Live y puerto serie USB.

![Reconstrucción con ESP32 clásico](evidencias_publicacion/esp32_clasico_montaje.jpeg)

![Montaje y dashboard durante una prueba física](evidencias_publicacion/esp32_live_integracion.png)

![Dos indicadores visuales activos](evidencias_publicacion/leds_activos.png)

La reconstrucción final conservó la finalidad del proyecto, aunque no volvió a integrar BLE. La evidencia inalámbrica pertenece a la etapa XIAO y HandSense Live pertenece a la etapa ESP32 clásico.

## Arquitectura final

```mermaid
flowchart LR
    FLEX[Flexivo + divisor] --> A1[GPIO34 · ADC1]
    FSR[FSR + divisor] --> A2[GPIO35 · ADC1]
    A1 --> ADC[ADC 12 bits · 11 dB]
    A2 --> ADC
    ADC --> FILTRO[Mediana · calibración · normalización]
    FILTRO --> GESTO[Histéresis y máquina de estados]
    GESTO --> LV[LED verde · GPIO25]
    GESTO --> LR[LED rojo · GPIO26]
    GESTO --> SERIE[USB serie · 115200 bit/s]
    SERIE --> LIVE[HandSense Live]
```

### Conexiones verificadas del ESP32 clásico

| Función | GPIO | Tipo | Observación |
|---|---:|---|---|
| Sensor flexivo | 34 | ADC1, entrada | Divisor resistivo externo; pin sin pull-up interno |
| FSR | 35 | ADC1, entrada | Divisor resistivo externo; pin sin pull-up interno |
| LED verde | 25 | Salida digital | Indica flexión activa; resistencia serie |
| LED rojo | 26 | Salida digital | Indica contacto activo; resistencia serie |
| Buzzer activo opcional | 27 | Salida digital | Implementado mediante etapa de accionamiento; deshabilitado al iniciar |
| Alimentación | USB / 3,3 V | Energía | USB alimenta la placa; sensores trabajan a 3,3 V y comparten GND |

El diagrama eléctrico y las precauciones de montaje están en [hardware/esp32_clasico/CONEXIONES.md](hardware/esp32_clasico/CONEXIONES.md).

## Demostración y resultados

![HandSense Live con datos físicos](evidencias_publicacion/handsense_live.png)

La grabación del cierre muestra variación de ambos canales, activación independiente de los LEDs y cuatro gestos completos acumulados. Los contadores de esa sesión son evidencia de funcionamiento, no una medición de exactitud ni un estudio clínico.

| Resultado | Naturaleza | Evidencia |
|---|---|---|
| Dos entradas analógicas y dos LEDs | Física, ESP32 clásico | [Fotogramas seleccionados](evidencias_publicacion/) |
| Señales y conteo en HandSense Live | Física por USB | [Aplicación Live](live/) |
| PING/ACK y comandos Flutter | Física por BLE, etapa XIAO | [Aplicación Flutter](mobile/) |
| Detector y adquisición | Simulada | [Wokwi de adquisición](firmware/adquisicion/) y [lógica](firmware/logica_gesto/) |
| Regresiones de firmware y Flutter | Automatizada | [Pruebas C++](firmware/xiao_integrado_tests/) y [pruebas Flutter](mobile/test/) |

## Estructura relevante

```text
handsense/
├── firmware/
│   ├── esp32_clasico_final/    # reconstrucción funcional del 2 de diciembre
│   ├── xiao_integrado/         # firmware histórico XIAO + BLE
│   ├── adquisicion/            # simulación Wokwi histórica
│   └── logica_gesto/           # detector y pruebas C++
├── live/                       # dashboard local por USB/serie
├── mobile/                     # aplicación Android Flutter + BLE
├── hardware/                   # planos y conexiones
├── evidencias_publicacion/     # selección visual pequeña y revisada
├── documentacion_final/        # informe, afiche y auditoría de cierre
├── HandSense_cierre_R3/        # cierre histórico y planificación
├── investigacion/              # antecedentes y decisiones
└── validacion/                 # protocolos y plantillas experimentales
```

## Reproducir el montaje final

### Requisitos

- ESP32 DevKit con módulo ESP-WROOM-32 de 30 pines.
- Sensor flexivo, FSR, dos resistencias para divisores, dos LEDs, resistencias serie, protoboard, jumpers y cable USB de datos.
- Arduino CLI con el core `esp32:esp32` instalado.
- Python 3; HandSense Live utiliza solamente la biblioteca estándar.

### Compilar y cargar el firmware

Desde la raíz de `handsense/`:

```bash
arduino-cli compile \
  --fqbn esp32:esp32:esp32 \
  firmware/esp32_clasico_final/handsense_demo47

arduino-cli board list

arduino-cli upload \
  --fqbn esp32:esp32:esp32 \
  --port /dev/ttyUSB0 \
  firmware/esp32_clasico_final/handsense_demo47
```

El puerto puede ser distinto. No cargar firmware sin comprobar primero alimentación, GND común y conexiones.

### Calibrar

Abrir el monitor serie a 115200 bit/s y enviar comandos de un carácter:

1. `r`: capturar reposo.
2. Mantener la pinza y enviar `p`.
3. `v`: mostrar referencias activas.
4. Continuar solo si se confirma una calibración válida.

La descripción completa está en [firmware/esp32_clasico_final/README.md](firmware/esp32_clasico_final/README.md).

### Ejecutar HandSense Live

```bash
python3 live/handsense_live_pruebas.py /dev/ttyUSB0
```

Luego abrir <http://127.0.0.1:8765>. El dashboard procesa telemetría serie local: no es una conexión Bluetooth.

### Aplicación Flutter histórica

```bash
cd mobile
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

La app busca el servicio GATT HS1 por UUID y no depende del nombre del modelo de placa. Para utilizarla con el ESP32 clásico sería necesario reintroducir BLE en el firmware final conservando el contrato documentado en [`mobile/lib/data/handsense_protocol.dart`](mobile/lib/data/handsense_protocol.dart).

## Documentación

- [Informe académico final](documentacion_final/HandSense_Informe_ENTREGA.pdf)
- [Afiche final 77 × 55 cm](documentacion_final/HandSense_Afiche_entrega.pdf)
- [Nota sobre fuentes de entrega](documentacion_final/README.md)
- [Verificación previa a publicación](documentacion_final/VERIFICACION_PUBLICACION.md)
- [Auditoría final de evidencias](documentacion_final/auditoria/INFORME_EVIDENCIAS.md)
- [Matriz de cumplimiento de la rúbrica](documentacion_final/auditoria/MATRIZ_RUBRICA.csv)
- [Índice razonado de figuras](documentacion_final/auditoria/INDICE_FIGURAS.md)
- [Carta Gantt original y actualizada](HandSense_cierre_R3/gantt/)
- [Informe LaTeX histórico R3](HandSense_cierre_R3/informe/informe.tex)
- [Investigación y bibliografía técnica](investigacion/)

## Limitaciones y trabajo futuro

- No existe validación clínica ni evaluación con pacientes.
- Las señales representan actividad relativa; no equivalen a grados ni newtons.
- Falta una comparación ADC–multímetro trazable y el cálculo experimental de error.
- NVS se implementó con checksum y relectura, pero no quedó documentado un ciclo completo de desconexión y recuperación.
- BLE se validó con el XIAO; el cierre con ESP32 clásico utilizó USB/serie.
- El montaje de protoboard requiere mayor sujeción y estabilidad eléctrica para convertirse en un sistema vestible reproducible.

Siguientes pasos: repetir la caracterización instrumental, documentar persistencia tras pérdida de energía, unificar BLE con el firmware final, mejorar el soporte vestible y estudiar otros dedos mediante protocolos definidos previamente.

## Licencia y uso

Proyecto académico experimental. El código y la documentación se conservan con fines educativos y de reproducibilidad; cualquier uso relacionado con salud requiere validación técnica, ética y clínica independiente.
