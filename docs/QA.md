# Pruebas de v0.1.0

**Estado**. Código de la primera versión compilado en macOS ARM64. Sin dispositivo en `adb devices -l`. El arranque en Meta Quest 2 sigue pendiente. Actualiza esta tabla al cambiar de versión y conserva la distinción entre ejecución en hardware y simulación de entradas.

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

## Repetir en el Mac

```sh
bash tools/test.sh
clang++ -fsanitize=address,undefined -fno-omit-frame-pointer -std=c++17 -O1 -g \
  -Ibuild/glm-1.0.1 -Ibuild -Isrc tests/core.cpp src/sculpt.cpp src/studio.cpp -o build/san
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
- [ ] Interrumpir el seguimiento y recuperar los mandos. Abrir el menú del sistema y volver. Salir y comprobar la copia de sesión y las ranuras.
- [ ] Esculpir durante diez minutos. Registrar tiempos de CPU y GPU, frecuencia del visor, fotogramas perdidos, memoria y pausas al exportar. A 72 Hz el presupuesto teórico por fotograma es de 13,89 ms.

Para cada fallo anota pasos, resultado esperado, resultado observado, frecuencia y registro depurado. No marques una prueba como superada a partir de una compilación correcta.
