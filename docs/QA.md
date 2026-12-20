# Pruebas de v0.1.0

**Falta la prueba en Meta Quest 2.** En esta sesión `adb devices -l` devolvió una lista vacía. Los resultados de escritorio cubren geometría, interfaz, archivos, shaders y empaquetado. Siguen pendientes el runtime OpenXR, los mandos Touch, el confort y la fluidez en el visor.

## Revisión de usabilidad en Linux

Base `587931e`, código probado `9da7c9d`. Debian x86_64, GCC 14.2, SDL 2.32.4, OpenGL ES 3.2 con Mesa llvmpipe 25.0.7 y Blender 4.3.2. Se ejecutaron las pruebas originales antes de editar el proyecto.

| Cómo reproducir en la base | Resultado corregido y comprobado |
|---|---|
| Guardar otra geometría sobre una ranura ocupada | El editor muestra el nombre del archivo. Cancelar conserva los bytes. Reemplazar requiere otra pulsación y afecta solo al formato elegido. |
| Perder seguimiento y volver con el gatillo pulsado sobre Pieza 01 | Se conserva la ranura hasta soltar y volver a pulsar. También se probó volver sobre la malla y terminar un agarre. |
| Pulsar un hueco del panel o Deshacer deshabilitado y arrastrar hasta la esfera | El panel retiene la pulsación. No se crea un trazo. |
| Arrastrar Mover lateralmente desde X = 0 con simetría | Se mantiene la simetría. El arrastre vertical sigue funcionando. Un toque sin cambio conserva Rehacer. |

### Cobertura adicional

- Pasaron los diez grupos de pruebas del núcleo, también con AddressSanitizer y UndefinedBehaviorSanitizer. Se ejercitaron seis botones de pincel, cinco materiales, límites de las palancas, tres ranuras y recuperación de historial.
- Se rechazaron VRS con cabecera, recuento, tamaño o coordenadas inválidas. Se probaron bloqueo del temporal, fallo al renombrar y falta de espacio con `/dev/full` en Linux. Se conservó el destino anterior. No se simuló un corte de alimentación.
- El OBJ exportado en segundo plano coincidió byte a byte con el de la geometría inicial incluso al reiniciar la malla y cambiar de ranura. Se comprobó el cierre con una escritura iniciada y el reintento tras un error.
- Pasaron 30 renderizados de la confirmación con cinco resoluciones, tres posiciones de cámara y dos variantes de shader. Se comprobaron los centros de los elementos, los índices del atlas y la lectura de píxeles. Las vistas desplazadas son sintéticas. Las capturas RGBA de la esfera y el gato coincidieron byte a byte con las de la primera compilación Linux previa a cambiar la interacción. Blender importó el gato con 40 962 vértices y 81 920 triángulos, sin aristas no manifold ni caras de área cero.
- Se verificaron el APK ARM64, la firma v3, la alineación, el paquete, NativeActivity, el requisito de seguimiento VR y las bibliotecas nativas. Se usaron JDK 21, API 35 y NDK 28.2.13676358. El APK de depuración de esta sesión se identifica por SHA-256 `d3186f4389fac9f7c4b813c009eda90889eeec2334caf733487b0bf74d0b1f16`. La clave local de pruebas puede diferir de instalaciones previas.
- Con un sustituto local de ADB, el instalador se detuvo ante un dispositivo sin conexión, sin autorización, varios dispositivos y otro modelo. Tampoco ordenó arrancar la aplicación tras fallar la instalación. En el caso simulado de Quest 2 sí solicitó el arranque. No se instaló nada en hardware.
- La prueba de diez minutos simulados completó 43 200 fotogramas, 600 trazos y 10 ciclos de guardado y lectura con igualdad exacta de posiciones. Alternó los seis pinceles, simetría, pérdida de seguimiento, giro y deshacer/rehacer. Se comprobaron normales y límites de posición cada segundo simulado.

### Costes observados en CPU

En una medición local con optimización `-O3`, preparar por primera vez el gato llevó 441 ms y escribir el OBJ del gato ocupó una mediana de 62,8 ms en 20 exportaciones. Ambas tareas pasan ahora a segundo plano. Con la preparación terminada, el fotograma de CPU que seleccionó el gato tardó 1,23 ms. El que **inició** la exportación tardó una mediana de 0,35 ms en 20 intentos. La escritura seguía en curso. Los tiempos excluyen el dibujo y OpenXR y dependen de la carga de la máquina. No estiman la frecuencia del visor.

### Repetir las pruebas adicionales

```sh
bash tools/test.sh --soak
bash tools/graphics-test.sh
bash tools/android.sh
```

La prueba larga avanza con pasos de 1/72 s sin sincronizar con un reloj real. El script gráfico para Linux deja la captura de la confirmación y los archivos de prueba en un subdirectorio nuevo de `build/`. Comprueba si Blender se ejecutó o se omitió.

## Resultados originales en macOS ARM64

| Área | Resultado observado |
|---|---|
| Clon local limpio | Se descargaron las dependencias, se comprobaron sus hashes y se compilaron pruebas, APK y escritorio. |
| Malla | Pasaron recuentos, orientación, aristas compartidas en ambos sentidos, impacto frontal y fallo fuera de la esfera. |
| Edición | Pasaron seis pinceles, localidad del efecto, normales finitas y unitarias, simetría en un impacto lateral, deshacer, rehacer y tope de 32. |
| Entradas sintéticas | Pasaron trazo continuo, pérdida de seguimiento, botones por rayo, ejemplo y su deshacer, ranura 2, agarre y centrado. |
| Archivos | Pasaron guardado y carga, ruta inexistente, truncamiento, NaN y comparación de índices de los 81 920 triángulos de un OBJ. |
| Memoria | El núcleo pasó con AddressSanitizer y UndefinedBehaviorSanitizer en el Mac de desarrollo. |
| Imagen | Se renderizaron la esfera y el ejemplo en OpenGL de macOS a 1600 × 1000. El clon limpio produjo una imagen RGB idéntica del ejemplo en el mismo equipo. |
| Empaquetado | APK ARM64 firmado, verificado con apksigner y zipalign. Manifiesto y dependencias nativas inspeccionados. |
| Quest 2 | Pendiente de instalación, arranque, shaders GLES, estéreo, mandos, vibración, almacenamiento, pausa y rendimiento. |

## Repetir el núcleo y las capturas en Mac o Linux

```sh
bash tools/test.sh
c++ -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -std=c++17 -O1 -g \
  -Ibuild/glm-1.0.1 -Ibuild -Isrc tests/core.cpp tests/usability.cpp src/sculpt.cpp src/studio.cpp -o build/san
build/san
bash tools/desktop.sh build/sphere.rgba
build/VrSculpting --example build/cat.rgba
python3 - <<'PY'
from PIL import Image, ImageChops
from pathlib import Path
for name, reference in [('sphere','desktop'),('cat','example')]:
    raw = Path('build/'+name+'.rgba').read_bytes()
    image = Image.frombytes('RGBA',(1600,1000),raw).transpose(Image.Transpose.FLIP_TOP_BOTTOM).convert('RGB')
    image.save('build/'+name+'.png')
    print(name, ImageChops.difference(image,Image.open('docs/'+reference+'.png')).getbbox())
PY
```

Un resultado None indica igualdad de píxeles. Diferencias de GPU, fuentes o controladores pueden modificar el antialiasing. Revisa las imágenes antes de sustituir referencias. La cifra de tiempo que imprime core-tests corresponde a 72 llamadas de CPU sin render ni OpenXR. No representa los fotogramas por segundo de Quest.

## Primera sesión física

Registra la revisión con `git rev-parse HEAD`, el SHA-256 del APK, la versión de Horizon OS, el tipo de mando, el modo sentado o de pie y la duración. Usa piezas de prueba o respalda las existentes. Sigue [QUEST](QUEST.md).

- [ ] Instalar y abrir dos veces. Comprobar el taller inmersivo, dos ojos, profundidad, escala, texto legible y ausencia de imagen plana.
- [ ] Girar la cabeza. El taller debe permanecer fijo. Pulsar Y mirando en otra dirección. Los paneles y la pieza deben quedar delante del usuario.
- [ ] Apuntar con el mando derecho, pulsar una vez, variar la presión y probar las cuatro direcciones de cada palanca. Comprobar que el rayo coincide con los botones y la vibración es breve.
- [ ] Probar los seis pinceles en la esfera. Alternar simetría, girar la pieza, arrastrar Mover más allá de la silueta. Deshacer y rehacer un trazo completo.
- [ ] Cargar el gato. Guardar en Pieza 01, iniciar otra esfera, cargar la primera pieza y exportar OBJ. Extraer con ADB y abrir en Blender. Verificar 40 962 vértices y 81 920 caras triangulares.
- [ ] Intentar sobrescribir VRS y OBJ por separado. Cancelar, cambiar de ranura y confirmar en otra prueba. Tras exportar, seguir editando y comprobar que la copia corresponde al momento de la pulsación.
- [ ] Interrumpir el seguimiento y recuperar los mandos con el gatillo pulsado. Comprobar que no se activa una acción antes de soltarlo. Abrir el menú del sistema y volver. Salir y comprobar la copia de sesión y las ranuras.
- [ ] Esculpir durante diez minutos. Registrar tiempos de CPU y GPU, frecuencia del visor, fotogramas perdidos, memoria y pausas al exportar. A 72 Hz el presupuesto teórico por fotograma es de 13,89 ms.

Para cada fallo anota pasos, resultado esperado, resultado observado, frecuencia y registro depurado. No marques una prueba como superada a partir de una compilación correcta.
