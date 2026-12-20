# Cómo funciona el editor

## Un fotograma

```text
Quest 2   -> quest.cpp   -> Input -> Studio::tick -> Sculpt
mac/Linux -> desktop.cpp -> Input       |              |
                                        | UI           | malla y revisión
                                        v              v
                                    Renderer::draw por vista
```

**Android.** NativeActivity y el glue del NDK entregan los eventos a `android_main`. Se espera a que haya ventana y estado RESUME. Se inicializan el cargador Android, la instancia OpenXR 1.0, EGL con pbuffer, la sesión, el perfil Oculus Touch y dos cadenas de imágenes. Se usa espacio LOCAL, estéreo primario y composición opaca. La máquina de estados ejecuta BeginSession al recibir READY y EndSession en STOPPING. Se procesan entradas con foco. Una pérdida de foco finaliza el trazo y solicita un punto de recuperación.

**Coordenadas.** El sistema del taller usa metros, Y arriba, frente hacia −Z. La primera pose válida fija el origen entre los ojos y conserva solo el giro horizontal del visor. Y reconstruye el anclaje y centra el modelo. La esfera de radio local 1 empieza a 80 cm de profundidad con radio visual de 19 cm. La matriz del modelo es traslación por rotación por escala uniforme. El rayo de selección se transforma a espacio local para que el pincel sea independiente de la escala visual.

**Interacción.** El mando derecho usa la pose aim, el izquierdo grip. La entrada incluye botones, ejes, gatillo y seguimiento. El umbral del gatillo es 0,14. `Studio::layout(false)` proyecta el puntero sobre los paneles en milímetros. Toda pulsación iniciada en el panel queda retenida hasta soltar, incluso sobre huecos o botones deshabilitados. Al recuperar el seguimiento, terminar un agarre o recentrar se espera a que el gatillo esté suelto. Fuera del panel, el rayo busca la cara frontal más próxima. `layout(true)` genera la vista con las mismas dimensiones. La simetría refleja las acciones en X local, incluso al girar la pieza. Los pulsos hápticos se solicitan al iniciar un trazo o activar una acción.

**Dibujo.** El dibujante usa GLSL ES 300 en Android y Linux y GLSL 150 en macOS. Se dibuja primero el fondo, después la malla indexada y finalmente paneles, texto y puntero. La base y la sombra son efectos visuales. El fragment shader muestra los anillos de simetría sobre los puntos próximos al impacto. El atlas de Manrope se genera sin bibliotecas de texto en tiempo de ejecución y se descomprime mediante zlib. En XR se renderiza cada ojo con su FOV, pose y buffer de profundidad. La malla se sube al cambiar la revisión.

## Geometría e historial

`Sculpt` comienza con un icosaedro. Se subdivide seis veces, compartiendo el punto medio por arista y normalizando cada posición. Se almacenan vecinos mediante las aristas dirigidas de cada cara orientada. En esta topología hay cinco o seis vecinos. Cada trazo usa una atenuación cúbica con distancia cuadrática normalizada por el radio. El tiempo por paso se limita a 40 ms para reducir saltos.

| Pincel | Operación |
|---|---|
| Añadir / Hundir | Desplazamiento en la normal interpolada del impacto con signo positivo o negativo |
| Suavizar | Interpolación hacia la media de los vecinos de la muestra anterior |
| Aplanar | Proyección parcial al plano del impacto |
| Mover | Arrastre en el plano perpendicular al rayo inicial, aplicado a la copia del inicio del trazo |
| Pellizcar | Contracción tangencial hacia el eje del pincel |

Se recalculan las normales ponderadas por área. El historial conserva posiciones antes de cada trazo, carga, ejemplo o reinicio. Cada copia ocupa 491 544 bytes, unas 15 MiB para 32 posiciones históricas. El primer cambio efectivo de un trazo guarda el estado anterior e invalida Rehacer. Un toque de Mover sin desplazamiento conserva Rehacer. En el centro de simetría se anula la componente X del arrastre. El ejemplo de gato se genera bajo demanda en una malla auxiliar y se conserva en memoria.

El coste actual de selección y normales es lineal en las caras. El pincel recorre todos los vértices. No hay protección completa contra auto-intersecciones. El taller interactivo prepara el ejemplo con `std::async` y habilita su botón cuando la geometría está disponible. La exportación OBJ usa otra tarea que recibe copias de posiciones, índices y ruta. Se admite una exportación a la vez. `Studio::tick` consulta ambos resultados sin esperar y actualiza el panel. La destrucción del taller espera a que terminen las tareas. El cierre forzoso del proceso aún puede interrumpirlas. La carga y el guardado VRS siguen siendo síncronos.

## Contrato de VRS1

En ARM64 Android y en los Mac probados se usa little-endian. El archivo tiene exactamente 491 552 bytes. El tamaño de `glm::vec3` se verifica en compilación.

| Offset en bytes | Datos | Validación |
|---|---|---|
| 0 | ASCII VRS1, 4 bytes | Debe coincidir |
| 4 | uint32, 40 962 | Debe coincidir con el número de vértices |
| 8 | 40 962 ternas XYZ float32 sin relleno | Cada vector debe tener longitud menor que 4 y componentes finitos |

La malla reconstruye conectividad y normales. La lectura se hace en memoria temporal antes de reemplazar la pieza. Se rechazan datos sobrantes. Las escrituras usan un archivo .tmp seguido de cierre y renombrado en el mismo directorio. Este mecanismo no garantiza persistencia ante un corte de alimentación.

La ranura n usa `pieza-n.vrs` y `pieza-n.obj`. El OBJ escribe coordenadas locales, grupo de suavizado y triángulos con índices desde 1. Se omiten UV, normales explícitas, texturas, material y transformación de escena. `sesion.vrs` es una copia de recuperación independiente en Android.
