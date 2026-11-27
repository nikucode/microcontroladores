# HandSense

Proyecto de **Alex Díaz Canales y María José Córdova** para Microcontroladores (UNAB). HandSense es un prototipo experimental vestible para mano izquierda que combina flexión y contacto para estudiar una pinza pulgar–índice, explicar su clasificación y comunicar eventos a una aplicación Android. No es un dispositivo clínico ni mide fuerza o ángulo sin calibración.

## Ruta de lectura

1. [Estado vigente y prioridades](LEER_PRIMERO.md).
2. [Auditoría consolidada](documentacion_actual/AUDITORIA_CONSOLIDADA_2026-11-21.md): matriz, contradicciones y estado Git.
3. [Guía pedagógica](documentacion_actual/GUIA_PEDAGOGICA.md): sensores → divisor → ADC → algoritmo → actuadores → BLE → Flutter.
4. [Reproducibilidad](documentacion_actual/REPRODUCIBILIDAD.md): comandos, resultados esperados y diagnóstico.
5. [Cronología y decisiones](documentacion_actual/CRONOLOGIA_Y_DECISIONES.md): septiembre–noviembre con vacíos explícitos.
6. [Montaje XIAO](documentacion_actual/MONTAJE_Y_CONEXIONES_XIAO.md), [inventario](documentacion_actual/INVENTARIO_Y_COMPRA.md) y [validación](validacion/PROTOCOLO_Y_CIERRE.md).
7. [Gantt vigente](documentacion_actual/GANTT_VIGENTE.md) y [rúbrica/tríptico](documentacion_actual/RUBRICA_Y_AFICHE.md).

## Qué existe

- `firmware/adquisicion/`: simulación histórica ESP32 DevKit con GPIO34/35.
- `firmware/logica_gesto/`: filtro, histéresis, detector estricto y pruebas C++.
- `firmware/ble_diagnostico/`: transporte GATT mínimo probado físicamente para anuncio, conexión, `PING`, rechazo de comandos inválidos y reconexión.
- `HandSense_cierre_R3/firmware/xiao_candidato/`: candidato integrado para XIAO ESP32-C3; compila y posee pruebas automatizadas, pero su adquisición física integrada todavía requiere validación.
- `mobile/`: aplicación Flutter Android con bienvenida, guía de mano izquierda, práctica, historial, dashboard y procedencia real/demostración separada.
- `app/`: demostración web histórica con datos simulados; no es la app móvil vigente.
- `validacion/`: BOM provisional, protocolo y plantilla vacía de ensayos físicos.
- `investigacion/` e `informe/`: antecedentes fechados; pueden contener decisiones reemplazadas.

## Estado comprobado al 27/11/2026

- **Flutter:** `flutter analyze` sin observaciones, **26/26 pruebas aprobadas** y APK debug compilada correctamente.
- **APK final de feria:** `mobile/build/app/outputs/flutter-apk/app-debug.apk`, SHA-256 `2f96366f7562622702cf820c46c14745e137e447b53ff3ae1905cb36f11e2259`.
- **Android:** APK instalada y ejecutada en un teléfono real. Se obtuvieron once capturas auténticas de bienvenida, inicio, dashboard, guía, preparación, demostración, resultados, historial y equipo.
- **Dashboard:** indicadores y gráficos permanecen visibles sin registros; separa actividad real y demostración, excluye lecturas no evaluables del porcentaje y ofrece un ejemplo simulado no persistente cuando corresponde.
- **BLE diagnóstico:** anuncio, conexión, `PING`, rechazo de comandos inválidos y reconexión comprobados físicamente con XIAO ESP32-C3. El diagnóstico no implementa `RESET` ni produce señales de sensores evaluables.
- **Firmware candidato:** compila para XIAO ESP32-C3 y mantiene el protocolo HS1, detector, calibración y seguridad sin cambios durante el cierre de Flutter.
- **Simulación:** existen simulaciones históricas y una variante automatizada del detector candidato. Deben distinguirse de mediciones físicas.
- **Pendiente físico:** validar adquisición integrada con flexivo y FSR sobre el guante izquierdo, calibrar rangos reales y comprobar una pinza completa con el firmware candidato.

La feria corresponde al **27/11/2026**. Los documentos y planes anteriores se conservan como registro histórico; no sustituyen el estado comprobado descrito aquí.

## Verificación rápida de la aplicación

```bash
cd mobile
flutter analyze
flutter test
flutter build apk --debug
sha256sum build/app/outputs/flutter-apk/app-debug.apk
```

La actualización final del dashboard está registrada en el commit `b429ead` de `main`.
