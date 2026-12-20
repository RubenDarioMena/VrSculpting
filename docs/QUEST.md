# Instalación y recuperación de piezas

## Instalar el APK de prueba

Necesitas un Meta Quest 2 con el modo de desarrollador habilitado, los dos mandos Touch y un cable USB de datos. En el ordenador usa [Android SDK Platform Tools](https://developer.android.com/tools/releases/platform-tools). La [guía de configuración de Meta](https://developers.meta.com/horizon/documentation/native/android/mobile-device-setup/) cubre la preparación del visor.

1. Conecta el visor encendido. Ponte el visor y autoriza la depuración USB únicamente para el equipo que quieras usar.
2. En una terminal ejecuta `adb devices -l`. El estado esperado es `device`. Si aparece `unauthorized`, acepta la solicitud en el visor. Si hay varios dispositivos, define `export ANDROID_SERIAL=SERIE_DEL_VISOR`.
3. Si tienes el repositorio y el APK, ejecuta desde la raíz lo siguiente, sustituyendo la ruta por la del archivo.

```sh
bash tools/install.sh "/ruta/VrSculpting-0.1.0-quest2.apk"
```

El script comprueba el modelo, instala y solicita el arranque. Si compilaste en este repositorio, basta con `bash tools/install.sh`. También puedes hacerlo manualmente con [ADB](https://developer.android.com/tools/adb) desde la carpeta de la descarga.

```sh
adb install -r VrSculpting-0.1.0-quest2.apk
adb shell am start -n com.rubendariomena.vrsculpting/android.app.NativeActivity
```

Para abrirla más tarde busca VrSculpting entre las aplicaciones de orígenes desconocidos del visor. Si el sistema exige confirmación, sigue las indicaciones del dispositivo.

## Guardar y sacar archivos

**Pieza 01 / 02 / 03** cambia la ranura de destino. No carga el archivo por sí sola. **Guardar** escribe un VRS editable. **Cargar** reemplaza la geometría actual y admite Deshacer. **Exportar OBJ** guarda la geometría visible sin requerir Guardar. La escala de visualización no afecta al OBJ. Si ya existe un archivo del mismo tipo, el panel muestra su nombre. Suelta el gatillo y pulsa **Reemplazar** para sustituirlo o **Cancelar** para conservarlo. Cambiar de ranura también cancela la confirmación. La exportación usa una copia de la malla y la ranura elegida al pulsar. Puedes seguir esculpiendo. Espera **OBJ exportado** antes de sacar el archivo con ADB.

En Quest, al perder el foco de la sesión XR o cerrar de forma ordenada, la app intenta escribir los cambios en `sesion.vrs`. Al abrir, intenta recuperarlo. Una interrupción brusca puede impedirlo. Guarda manualmente las piezas importantes.

Con almacenamiento externo de la app disponible, la ruta prevista se obtiene a partir de `ANativeActivity.externalDataPath`. Para listar, recuperar la primera exportación y respaldar todas las piezas:

```sh
D=/sdcard/Android/data/com.rubendariomena.vrsculpting/files
adb shell ls -l "$D"
adb pull "$D/pieza-1.obj" .
adb pull "$D" ./respaldo-vrsculpting
```

Para restaurar una pieza, cierra la aplicación, confirma que no vas a sobrescribir otra pieza importante y ejecuta `adb push pieza-1.vrs "$D/pieza-1.vrs"`. Abre el editor, selecciona Pieza 01 y pulsa Cargar. El acceso a esa ruta depende del sistema del visor. Si Android solo ofrece almacenamiento interno privado, esta versión carece de un selector de archivos compartido. En macOS y Linux los proyectos se guardan en `build/projects/`; cópialos antes de eliminar esa carpeta.

## Diagnóstico

| Síntoma | Qué revisar |
|---|---|
| ADB no lista el visor | Cable de datos, modo desarrollador, depuración USB y visor desbloqueado. |
| INSTALL_FAILED_UPDATE_INCOMPATIBLE | La app instalada está firmada con otra clave. Usa el mismo almacén. Respalda las piezas antes de considerar una desinstalación, que puede borrar los archivos. |
| Aparece una ventana plana o se cierra | Captura el registro indicado abajo. Verifica el manifiesto, el cargador de OpenXR y los eventos de sesión. |
| El panel está desplazado | Mira al frente y pulsa Y. El botón Centrar del panel solo restaura la pieza. |
| El rayo no aparece | Comprueba el seguimiento del mando derecho y que la app tiene foco. Suelta el agarre izquierdo para esculpir. Tras perder el seguimiento o volver del menú, suelta el gatillo derecho y vuelve a pulsarlo. |

```sh
adb shell getprop ro.product.model
adb shell getprop ro.build.version.release
adb logcat -d -s VrSculpting OpenXR-Loader AndroidRuntime libc
```

Revisa los registros antes de compartirlos y elimina datos personales y números de serie.
