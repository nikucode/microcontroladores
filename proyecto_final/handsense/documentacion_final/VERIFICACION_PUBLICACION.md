# Verificación previa a publicación

Fecha: 3 de diciembre de 2026.

## Resultados

| Verificación | Resultado |
|---|---|
| Sintaxis `handsense_live_pruebas.py` | Correcta mediante `python3 -m py_compile` |
| Enlaces relativos del README | Todos los destinos locales existen |
| PDF del informe | 30 páginas, carta, no cifrado |
| PDF del afiche | 1 página, 77 × 55 cm, no cifrado |
| Pruebas C++ de lógica histórica | 9 aprobadas |
| Regresiones C++ del firmware físico | 14 grupos aprobados |
| Compilación ESP32 clásico | Exitosa con Arduino CLI 1.6.0 y Arduino-ESP32 3.3.12 |
| Uso ESP32 clásico | 296.616 bytes de programa (22%) y 23.404 bytes de RAM dinámica (7%) |
| `flutter analyze --no-pub` | Sin observaciones |
| `flutter test --no-pub` | Bloqueado por sandbox: no permite crear socket local en `127.0.0.1` |
| `flutter build apk --debug --no-pub` | Bloqueado por sandbox/Gradle: no pudo determinar una IP wildcard utilizable |
| APK preexistente | SHA-256 `2f96366f7562622702cf820c46c14745e137e447b53ff3ae1905cb36f11e2259`, igual al cierre documentado |

Los bloqueos de Flutter ocurrieron antes de ejecutar las pruebas o compilar código y corresponden a restricciones de red/socket del entorno. No se modificó la aplicación para eludirlas.

## Archivos finales localizados

- `HandSense_Informe_ENTREGA.pdf`: SHA-256 `2c711e7c7f3e6a3ad9c9a126c592d7236026d16f3ac0bd153da580ce19eb02e0`.
- `HandSense_Afiche_entrega.pdf`: SHA-256 `ae267b7e50a94db42d11889dccf81718ba32c18a5fc1c2263fa3d2bc82d436cc`.

No se localizaron `HandSense_Informe_ENTREGA.tex` ni `HandSense_Overleaf_ENTREGA.zip`; no se reemplazaron por revisiones históricas.

## Exclusiones deliberadas

- Videos originales: se conservaron localmente, pero se publican fotogramas seleccionados para evitar inflar el historial y exponer material innecesario.
- ZIP de evidencias de 43 MB: su contenido útil fue seleccionado y organizado; no se duplica el paquete completo.
- APK debug de 190 MB: artefacto regenerable y demasiado grande para el historial Git ordinario.
- Directorios `build/`, `.dart_tool/`, respaldos, exports de conversaciones y paquetes históricos duplicados.

No se detectaron credenciales, tokens o secretos en los archivos seleccionados para publicación.
