# Relevo de VrSculpting

El objetivo es que una persona con Meta Quest 2 pueda modelar y conservar una pieza en VR. El idioma de la interfaz y la documentación es español. La primera entrega es una versión experimental para instalación lateral.

## Punto de partida

1. Consulta `git status`, el [README](README.md), [QA](docs/QA.md) y el [plan de trabajo](docs/ROADMAP.md). Comprueba qué resultados se obtuvieron realmente en hardware. El primer pendiente de v0.1.0 es probar en el visor.
2. Ejecuta `bash tools/test.sh` antes y después de cambiar motor o interacción. Para comprobar el aspecto en macOS usa `bash tools/desktop.sh --example`. Para probar el empaquetado ejecuta `bash tools/android.sh`. Las dependencias, rutas y variables se detallan en [BUILD](docs/BUILD.md).
3. Si vas a probar en un Quest 2 disponible y autorizado, sigue [QUEST](docs/QUEST.md). Registra modelo, versión del sistema, revisión Git, APK, resultados y fallos en QA. Las pruebas de escritorio no acreditan el seguimiento ni la composición estereoscópica.
4. Actualiza la documentación del comportamiento que cambies y deja el siguiente paso concreto. No publiques credenciales, volcados con identificadores, claves, piezas personales ni la carpeta build.

## Dónde cambiar cada cosa

| Tarea | Entrada | Comprobación |
|---|---|---|
| Pincel o geometría | `src/sculpt.hpp`, `src/sculpt.cpp` | Radio, simetría, valores finitos, deshacer, rehacer y ejemplo |
| Botones o mandos | `src/studio.cpp`, `src/quest.cpp`, `src/desktop.cpp` | Rayo sobre ambos paneles, teclas y gatillo |
| Render | `src/renderer.cpp` | Capturas, ambos ojos y rendimiento del visor |
| Nueva etiqueta o icono | `tools/atlas.py` y `Studio::layout` | Atlas de 128 celdas, acentos, ancho de texto y puntero |
| APK y ciclo de vida | `android/AndroidManifest.xml`, `tools/android.sh`, `src/quest.cpp` | Firma, arranque, pausa, reanudación y copia local |
| Persistencia | `Sculpt::save/load/obj` y `Quest::checkpoint` | Compatibilidad, archivo corrupto, error de escritura y OBJ |

## Contratos importantes

- [Arquitectura](docs/ARCHITECTURE.md) documenta espacios, coordenadas, control de versiones y formato binario. El orden de subdivisión determina los índices de VRS1. Si lo alteras, versiona el formato y deja un lector de las piezas antiguas.
- La geometría es común a ambos ojos. Ejecuta las mutaciones una vez por fotograma. Al cambiar vértices actualiza normales y revisión. El índice se carga una sola vez y presupone topología fija.
- Los identificadores de los seis pinceles coinciden con botones, nombres, iconos, teclas y cambio cíclico. Al ampliarlos revisa esos lugares y el primer valor de `Command`.
- Los scripts escriben en `build/`. Puede contener piezas y el almacén de firma local. Presérvalos antes de limpiar la compilación. El icono y Manrope están versionados. El atlas generado y las dependencias descargadas son regenerables.
- Usa el estilo de `.clang-format` para C++. Mantén las pruebas del núcleo independientes de Android, SDL y el visor.

## Sugerencia para la próxima sesión

> Lee AGENTS.md y docs/QA.md. Valida v0.1.0 en el Quest 2 conectado. Empieza por arranque, entrada Touch, un trazo y recuperación de un OBJ. Registra los resultados observados. Si no hay visor, trabaja en una tarea de escritorio del plan y deja las pruebas físicas marcadas como pendientes.
