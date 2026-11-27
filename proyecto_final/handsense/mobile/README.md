# HandSense móvil — versión de feria 27/11/2026

Aplicación Flutter para acompañar el prototipo HandSense. Presenta la secuencia de pinza pulgar–índice de la **mano izquierda**, permite explorar resultados simulados y recibe eventos reales mediante BLE cuando el firmware y las señales están disponibles.

HandSense es un prototipo universitario experimental. No es un dispositivo clínico y no mide fuerza, ángulo ni capacidad funcional.

## Estado verificado

- `flutter analyze`: sin observaciones.
- `flutter test`: **26/26 pruebas aprobadas**.
- `flutter build apk --debug`: compilación exitosa.
- APK instalada y ejecutada en un teléfono Android real.
- BLE diagnóstico comprobado con XIAO ESP32-C3: conexión, `PING`, rechazo de comandos inválidos y reconexión.
- Commit del dashboard final: `b429ead`.

APK:

```text
build/app/outputs/flutter-apk/app-debug.apk
SHA-256: 2f96366f7562622702cf820c46c14745e137e447b53ff3ae1905cb36f11e2259
```

## Recorrido de la aplicación

La navegación principal conserva cuatro destinos:

1. **Inicio:** preparación de práctica, acceso a la guía, procedencia de datos y dashboard.
2. **Guía:** cinco fases ilustradas para mano izquierda, sin generar intentos ni alterar el historial.
3. **Historial:** resumen y detalle de las sesiones terminadas, con procedencia real o simulada.
4. **Equipo:** conexión BLE, disponibilidad de señales, comprobaciones, accesibilidad e información del prototipo.

La bienvenida aparece una vez por arranque en frío y permite entrar mediante **Comenzar**. No borra preferencias, sesiones ni datos.

## Dashboard de actividad

El dashboard muestra permanentemente:

- Intentos totales.
- Pinzas completas.
- Intentos incompletos.
- Intentos sin lectura fiable.
- Intentos evaluables.
- Porcentaje de pinzas completas.
- Gráfico de cantidades por resultado.
- Evolución porcentual de las últimas siete sesiones.

El porcentaje se calcula como:

```text
pinzas completas / intentos evaluables × 100
```

Las lecturas no fiables quedan fuera del denominador. Sin intentos evaluables se muestra `—`. Los gráficos conservan estructura, títulos y escala aunque no existan sesiones.

### Actividad real y demostración

Los datos reales y simulados nunca se mezclan. La vista real comienza seleccionada. Si la demostración todavía no tiene sesiones, se presenta un ejemplo explícitamente rotulado como **simulado y no guardado**: cinco resultados, con una pinza completa, tres intentos incompletos y uno no evaluable. Esto no representa mediciones físicas.

## Arquitectura relevante

- `lib/data/attempt.dart`: resultados, sesiones inmutables y estadísticas derivadas.
- `lib/data/ble_attempt_source.dart`: permisos, búsqueda, conexión GATT, notificaciones, `PING` y `RESET` según HS1.
- `lib/data/handsense_protocol.dart`: UUID y mensajes del contrato HS1.
- `lib/ui/session_model.dart`: sesión activa, seguridad, contadores e historial temporal.
- `lib/ui/screens.dart`: bienvenida, pantallas, guía, dashboard y componentes visuales.
- `lib/main.dart`: navegación, tema y preferencias de accesibilidad.
- `test/widget_test.dart`: regresión funcional, dashboard, navegación, guía, historial, contraste y diseños con texto ampliado.

## Alcance BLE comprobado

La conexión BLE no implica que los sensores estén listos. La práctica real permanece bloqueada ante señales no evaluables.

El sketch de diagnóstico responde `PING`, pero no confirma `RESET`; por ello un resultado “no confirmado” al probar RESET con ese sketch es el comportamiento esperado. La validación física de RESET y de los contadores requiere el firmware candidato integrado.

No se inventan ADC, milivoltios, fuerza ni ángulos. La demostración utiliza resultados predefinidos y claramente identificados.

## Compilar, probar e instalar

```bash
cd ~/Documents/Github/microcontroladores/proyecto_final/handsense/mobile

flutter analyze &&
flutter test &&
flutter build apk --debug &&
sha256sum build/app/outputs/flutter-apk/app-debug.apk

adb devices
adb install -r build/app/outputs/flutter-apk/app-debug.apk
```

`adb install -r` actualiza la aplicación conservando normalmente sus preferencias y datos.

## Evidencia Android del cierre

Se conservaron once capturas auténticas, obtenidas mediante `adb exec-out screencap -p`, en:

```text
~/Pictures/HandSense_feria/dashboard_final/
```

Incluyen bienvenida, dashboard real, dashboard de demostración, guía de mano izquierda, pinza, preparación, ejercicio simulado, resultado, historial, detalle y equipo. Las capturas de demostración no constituyen evidencia de adquisición física ni reemplazan las pruebas históricas auténticas de BLE.

## Pendientes físicos

- Validar conjuntamente flexivo y FSR sobre el guante izquierdo.
- Confirmar orientación, sujeción, cableado y rangos útiles.
- Ejecutar calibración física reproducible.
- Verificar una pinza completa reconocida por el firmware candidato.
- Confirmar `RESET` y estado de contadores con el candidato integrado.

Estas tareas no afectan la validación de software de la APK, pero son necesarias antes de afirmar que el sistema físico completo está validado.
