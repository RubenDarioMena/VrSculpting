# Prioridades después de v0.1.0

## 1. Validación física

El riesgo principal es la integración con el runtime de Quest 2. Completar [QA](QA.md) antes de ampliar las herramientas. Si falla el arranque, identificar el último mensaje de VrSculpting y aislar inicialización del cargador, sesión, EGL, compilación GLSL o entrada Touch. Considerar terminada la etapa cuando se pueda editar, guardar, recuperar y extraer una pieza en hardware real.

## 2. Rendimiento y fiabilidad

- Medir primero. Si domina la selección de triángulos, añadir una jerarquía espacial actualizable. Conservar el recorrido lineal como referencia para pruebas de intersección.
- Si dominan las normales y la subida a GPU, registrar vértices modificados y caras adyacentes. Comparar normales y capturas con el cálculo completo. Evaluar multivista solo después de medir el coste por ojo.
- Pasar exportación y generación inicial del ejemplo a trabajo fuera del hilo de render si provocan pausas. Trabajar con instantáneas de posiciones, mantener la escritura temporal y mostrar el resultado al finalizar.
- Añadir confirmación antes de sobrescribir ranuras, miniaturas y un selector de destino para exportar sin ADB. Probar interrupciones durante la escritura y espacio insuficiente.

## 3. Ergonomía

Probar distancias, tamaños de texto y sensibilidad con usuarios sentados y de pie. Añadir intercambio de mano dominante, agarre con dos manos para escalar y modo de contacto directo. Mantener el rayo para los paneles. Evaluar un botón para ocultar los paneles cuando se amplía la pieza.

## 4. Evolución del motor

Empezar por máscaras y nuevos pinceles sobre la topología actual. Antes de remallar, diseñar VRS2 con conectividad explícita, límites de memoria y lectura de VRS1. Hay cuatro dependencias que cambiar juntas para admitir topología variable: vecinos, historial, buffer de índices y persistencia. Añadir pruebas que importen una pieza de v0.1.0 y la vuelvan a abrir sin pérdida. Después evaluar múltiples objetos, capas, pintura e intercambio GLB.
