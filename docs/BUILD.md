# Compilar VrSculpting

Ejecuta los comandos desde la raíz del repositorio. El proyecto se ha compilado en macOS ARM64 y Linux x86_64. La última ronda de pruebas se hizo en Linux. No se necesita un editor de juegos, Gradle ni un proyecto Java.

## Base

Instala un compilador C++17, Bash, curl, shasum, zip, unzip, tar y Python 3 con Pillow. En macOS puedes usar las herramientas de línea de comandos de Xcode y SDL2 de Homebrew. Esta versión se comprobó con Pillow 12.2.0. Una configuración aislada posible es la siguiente.

```sh
python3 -m venv build/venv
source build/venv/bin/activate
python3 -m pip install Pillow==12.2.0
bash tools/test.sh
```

Si vas a ejecutar el editor macOS, instala SDL2 con `brew install sdl2` y comprueba `sdl2-config --version`. Ejecuta `bash tools/desktop.sh` o `bash tools/desktop.sh --example`. El binario queda en `build/VrSculpting`. El escritorio usa OpenGL de macOS y una ventana SDL2 con ratón.

En Linux instala las cabeceras de SDL2, zlib y OpenGL ES 3 (paquetes `libsdl2-dev`, `zlib1g-dev` y `libgles-dev` en Debian). Para ejecutar sin pantalla usa un controlador Mesa con EGL y `SDL_VIDEODRIVER=offscreen`. La prueba gráfica usa este modo de forma predeterminada. Si se encuentra Blender en PATH se usa su importador OBJ (probado con 4.3.2). Las pruebas del núcleo siguen sin necesitar SDL, Blender ni Android.

```sh
bash tools/test.sh
bash tools/graphics-test.sh
SDL_VIDEODRIVER=offscreen bash tools/desktop.sh build/sphere.rgba
```

## Android ARM64

Usa JDK 21 y Android SDK. En macOS se detectan el JBR de Android Studio y el SDK en `$HOME/Library/Android/sdk`. Si usas otras rutas, configura `JAVA_HOME`, `ANDROID_HOME` y, si procede, `ANDROID_NDK_HOME`. Instala estos paquetes desde SDK Manager o con el siguiente comando si tienes sdkmanager en PATH.

```sh
sdkmanager "platform-tools" "platforms;android-35" "build-tools;35.0.0" "ndk;28.2.13676358"
bash tools/android.sh
```

1. `tools/deps.sh` descarga GLM y el AAR de OpenXR en `build/` y verifica SHA-256 antes de extraerlos. Después se reutilizan las descargas. Si un hash falla, revisa el origen antes de sustituirlo.
2. `tools/atlas.py` usa Manrope para crear `build/atlas.hpp` con métricas e iconos. Ejecuta `python3 tools/atlas.py --icon` para regenerar también el icono del lanzador.
3. Clang del NDK compila el glue de NativeActivity en C y el resto en C++17. Enlaza libc++ estáticamente. Se conserva `build/libvrsculpting.so` sin quitar símbolos y se empaqueta una copia reducida. Mínimo API 29, destino API 35, ABI arm64-v8a.
4. AAPT2 compila los recursos, el manifiesto y los avisos de licencia. El script añade las dos bibliotecas, alinea el APK, lo firma y verifica firma y alineación. Escribe `build/VrSculpting.apk` e imprime su SHA-256.

Para pruebas se usa el almacén Android de depuración existente o, si falta, se crea `build/debug.keystore`. Consérvalo si necesitas actualizar sin desinstalar. Para firmar con tu propia clave define `VRS_KEYSTORE`, `VRS_ALIAS` y `VRS_PASS` en el entorno. El script asume la misma contraseña para almacén y clave. Evita guardar secretos en Git o en el historial de la terminal. La firma de prueba sirve para instalación lateral, no constituye una publicación en la tienda.

## Comprobaciones manuales

```sh
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
"$SDK/build-tools/35.0.0/aapt" dump badging build/VrSculpting.apk
"$SDK/build-tools/35.0.0/apksigner" verify --verbose build/VrSculpting.apk
"$SDK/build-tools/35.0.0/zipalign" -c -P 16 4 build/VrSculpting.apk
unzip -l build/VrSculpting.apk
```

Comprueba el paquete `com.rubendariomena.vrsculpting`, actividad `android.app.NativeActivity`, requisito de seguimiento VR, `libopenxr_loader.so` y `libvrsculpting.so`. Un hash distinto entre compilaciones puede reflejar marcas de tiempo o la clave local. El hash de un APK publicado identifica solo ese archivo.
