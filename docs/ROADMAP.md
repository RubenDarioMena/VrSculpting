# Prioridades después de v0.1.0

## 1. Validación física

El riesgo principal es la integración con el runtime de Quest 2. Completar [QA](QA.md) antes de ampliar las herramientas. Si falla el arranque, identificar el último mensaje de VrSculpting y aislar inicialización del cargador, sesión, EGL, compilación GLSL o entrada Touch. Considerar terminada la etapa cuando se pueda editar, guardar, recuperar y extraer una pieza en hardware real.

Primera prueba con usuarios tras verificar el arranque. Pedir a una persona sentada y otra de pie que creen una hendidura, la deshagan, recuperen el gato desde una ranura y exporten una copia. Dejar que descubran los controles. Registrar tiempo hasta el primer trazo, pulsaciones fallidas, peticiones de ayuda, errores de ranura y molestias. Detener la sesión ante malestar. Priorizar cualquier pérdida de datos o bloqueo antes de ajustar la interfaz.

## 2. Rendimiento y fiabilidad

- Medir primero. Si domina la selección de triángulos, añadir una jerarquía espacial actualizable. Conservar el recorrido lineal como referencia para pruebas de intersección.
- Si dominan las normales y la subida a GPU, registrar vértices modificados y caras adyacentes. Comparar normales y capturas con el cálculo completo. Evaluar multivista solo después de medir el coste por ojo.
- Medir en Quest 2 la preparación del gato durante el arranque y el coste de copiar la malla al iniciar la exportación. Verificar que el seguimiento sigue fluido mientras trabaja el hilo secundario.
- Probar la confirmación y la recuperación con el menú del sistema, cierre durante una escritura y almacenamiento casi lleno en Android. Después, añadir miniaturas e investigar un selector de destino para exportar sin ADB.

## 3. Ergonomía

Probar distancias, tamaños de texto y sensibilidad con usuarios sentados y de pie. Añadir intercambio de mano dominante, agarre con dos manos para escalar y modo de contacto directo. Mantener el rayo para los paneles. Evaluar un botón para ocultar los paneles cuando se amplía la pieza.

## 4. Evolución del motor

Empezar por máscaras y nuevos pinceles sobre la topología actual. Antes de remallar, diseñar VRS2 con conectividad explícita, límites de memoria y lectura de VRS1. Hay cuatro dependencias que cambiar juntas para admitir topología variable: vecinos, historial, buffer de índices y persistencia. Añadir pruebas que importen una pieza de v0.1.0 y la vuelvan a abrir sin pérdida. Después evaluar múltiples objetos, capas, pintura e intercambio GLB.
