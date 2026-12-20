# VrSculpting

Taller de escultura en realidad virtual para Meta Quest 2. Se empieza con una esfera de arcilla y se trabaja con los mandos Touch. La interfaz está en español. El motor usa C++17, OpenXR y OpenGL ES 3.

**v0.1.0 · Versión experimental**. El APK ARM64 está compilado y firmado para pruebas. El editor se ha ejecutado en macOS y Linux. Falta validar el arranque, los mandos, la comodidad y el rendimiento en un Quest 2 físico.

![Captura del editor de escritorio con la cabeza de gato esculpida mediante pinceles](docs/example.png)

*Captura de la versión de escritorio. El ejemplo editable se genera en el motor con los pinceles Mover, Hundir y Añadir.*

## Primeros minutos

1. Sigue la [guía de instalación en Quest 2](docs/QUEST.md). Si has recibido el APK, puedes instalarlo directamente con ADB sin compilar.
2. Mira al frente. Si el taller queda desplazado, pulsa **Y**. Apunta a la esfera con el mando derecho. El círculo indica el alcance del pincel y el segundo círculo señala la simetría.
3. Aprieta ligeramente el gatillo derecho para añadir volumen. Suéltalo para terminar el trazo. Selecciona **Hundir** para crear una cavidad y **Suavizar** para difuminar los bordes.
4. Mantén el agarre izquierdo y gira la muñeca para ver el otro lado de la pieza. Para probar una forma más compleja, elige **Ejemplo · Gato**. **Deshacer** recupera la geometría anterior.
5. En el panel derecho, pulsa **Pieza 01** para cambiar de ranura, elige **Guardar** y usa **Exportar OBJ** para abrir la malla en otra aplicación. Si ya existe un archivo del mismo tipo, comprueba su nombre y elige **Reemplazar** o **Cancelar**. Antes de copiar un OBJ, espera el aviso **OBJ exportado**.

| Control en Quest 2 | Acción |
|---|---|
| Mando derecho y gatillo | Apuntar, elegir un botón o esculpir con presión variable |
| Palanca derecha vertical / horizontal | Ajustar radio / intensidad |
| Agarre izquierdo | Trasladar y girar la pieza con la mano |
| Palanca izquierda horizontal / vertical | Girar / cambiar tamaño en pantalla |
| A / B | Deshacer / rehacer |
| X / Y | Pincel siguiente / recentrar el taller y la pieza |

Los pinceles **Añadir** y **Hundir** desplazan la superficie. **Suavizar** promedia los vértices cercanos. **Aplanar** aproxima el relieve al plano del pincel. **Mover** arrastra desde el inicio del trazo y **Pellizcar** concentra el relieve. Con Mover, la distancia del arrastre controla el efecto. Si empiezas exactamente en el plano de simetría, el desplazamiento lateral se anula. Desactiva la simetría para mover el centro hacia un lado. Para detalles pequeños, reduce el radio y amplía la pieza.

## Probar y compilar

Con las [dependencias instaladas](docs/BUILD.md) en macOS o Linux, ejecuta estos comandos desde la raíz del repositorio.

```sh
bash tools/test.sh
bash tools/desktop.sh --example
```

Elimina el argumento `--example` para iniciar con la esfera. Clic izquierdo para esculpir o pulsar botones, clic derecho y arrastre para girar, rueda para ampliar, Mayús y rueda para modificar el radio. Teclas 1 a 6 para los pinceles, Z / Y para el historial, C para centrar y Esc para salir.

En Linux, `bash tools/graphics-test.sh` prueba los shaders y, si tienes Blender instalado, abre el OBJ del gato.

Configura el [entorno Android](docs/BUILD.md) antes de compilar e instalar el APK.

```sh
bash tools/android.sh
bash tools/install.sh
```

El APK se genera en `build/VrSculpting.apk`. El segundo comando requiere un visor conectado y autorizado.

## Alcance

Una pieza con 40 962 vértices y 81 920 triángulos, simetría X local, cinco acabados de visualización, hasta 32 pasos de historial y tres ranuras locales. Se guarda la geometría. El material, la pose, la escala de visualización y el historial se descartan al cerrar. La app no necesita una cuenta propia ni solicita acceso a Internet.

La topología es fija. Los estiramientos fuertes pueden plegar triángulos. Todavía faltan remallado, capas, pintura, máscaras, importación y edición de varias piezas.

## Continuar el proyecto

- [AGENTS.md](AGENTS.md) orienta a la próxima instancia o colaborador.
- [Instalación, controles de diagnóstico y copias](docs/QUEST.md)
- [Compilación y dependencias](docs/BUILD.md)
- [Arquitectura y formato VRS1](docs/ARCHITECTURE.md)
- [Pruebas realizadas y protocolo para el visor](docs/QA.md)
- [Trabajo pendiente por prioridad](docs/ROADMAP.md)
- [Dependencias y licencias](docs/THIRD_PARTY.md)

![Vista inicial del editor con simetría X en la versión de escritorio](docs/desktop.png)
