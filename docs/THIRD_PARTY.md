# Componentes de terceros

| Componente | Uso | Aviso |
|---|---|---|
| [GLM 1.0.1](https://github.com/g-truc/glm/tree/1.0.1) | Matemáticas en cabeceras. Se utiliza bajo MIT. | [GLM.txt](../licenses/GLM.txt) |
| [OpenXR Loader 1.1.57](https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.57/) | Cabeceras y biblioteca ARM64 del AAR oficial de Khronos | [OpenXR.txt](../licenses/OpenXR.txt) |
| [Android NDK](https://developer.android.com/ndk) | NativeActivity, glue y toolchain. El glue se compila desde el NDK local. | [Android.txt](../licenses/Android.txt) |
| [Manrope](https://github.com/google/fonts/tree/main/ofl/manrope) | Fuente variable incluida en assets y rasterizada al compilar | [Manrope.txt](../licenses/Manrope.txt) |
| [SDL2](https://www.libsdl.org/) | Ventana y eventos en el editor de macOS y Linux. Dependencia local. | [Licencia zlib](https://www.libsdl.org/license.php) |
| [Pillow](https://python-pillow.org/) | Generación local de recursos | [Licencia](https://github.com/python-pillow/Pillow/blob/main/LICENSE) |

La carpeta licenses se empaqueta en los assets del APK. OpenGL ES, EGL, zlib y las interfaces del sistema Android se enlazan como bibliotecas del dispositivo. Los avisos de terceros corresponden a sus respectivos componentes.

Referencias de implementación de Khronos para [NativeActivity y permisos](https://github.com/KhronosGroup/OpenXR-SDK-Source/blob/main/src/tests/hello_xr/AndroidManifest.xml) y [enlace GLES con OpenXR](https://github.com/KhronosGroup/OpenXR-SDK-Source/blob/main/src/tests/hello_xr/graphicsplugin_opengles.cpp).
