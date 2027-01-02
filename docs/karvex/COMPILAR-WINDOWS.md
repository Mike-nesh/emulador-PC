# Compilar KARVEX en Windows x64

KARVEX es un fork de Eden (GPLv3 o posterior). La referencia general sigue en `docs/Build.md` y `docs/Deps.md`. Esta guía recoge el camino que se probó con este código.

## Qué no hacer

- No actives `ENABLE_UPDATE_CHECKER`. El CMake de KARVEX lo vuelve a apagar: ese actualizador descarga builds oficiales de Eden y sustituiría este fork.
- No copies `prod.keys`, firmware ni juegos al repositorio.
- No actives frame generation para “ganar FPS”.
- No cambies el nombre de las carpetas de partidas.

## Herramientas

- Generador **Ninja**. El generador de Visual Studio no sirve para los módulos C++20 de este árbol.
- **CMake 4.5 o superior** para el frontend Qt.
- **GCC 16+** en MSYS2 UCRT64, o **clang-cl 23+** con las herramientas de Visual Studio. El compilador MSVC (`cl.exe`) no está soportado.
- Git. Con clang-cl hace falta además el Vulkan SDK.

La combinación probada fue MSYS2 UCRT64, GCC 16.2.0 y CMake 4.5.2. La ruta con clang-cl no se probó.

## Dependencias en MSYS2 UCRT64

Abre la terminal **MSYS2 UCRT64** y actualiza el sistema con `pacman -Syu`. Después:

```sh
pacman -S --needed git make autoconf libtool automake-wrapper jq patch pactoys
pacboy -S --needed toolchain:p ninja:p cmake:p nasm:p qt6-base:p qt6-charts:p qt6-tools:p qt6-svg:p \
  vulkan-memory-allocator:p vulkan-devel:p vulkan-loader:p glslang:p spirv-tools:p spirv-headers:p \
  boost:p lz4:p zlib:p zstd:p enet:p opus:p libusb:p openssl:p sdl3:p ffmpeg:p catch:p quazip-qt6:p
```

## Configurar y compilar

Usa una carpeta de build nueva si cambias de compilador.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DYUZU_TESTS=ON -DYUZU_ROOM_STANDALONE=OFF
cmake --build build --target yuzu tests
```

Con clang-cl, desde una consola de desarrollo x64 de Visual Studio, añade `-DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl` al configurar.

Opcional: `-DKARVEX_X86_64_V3=ON` genera un binario para x86-64-v3 ajustado a Zen 3. Está apagado por defecto. En la VM de prueba esa variante enlazó, pasó `tests.exe` y abrió la ventana. No se ha arrancado en el Ryzen 7 5700G.

Los binarios quedan en `build/bin/eden.exe` y `build/bin/tests.exe`. El ejecutable conserva el nombre `eden.exe`; el título de la ventana dice KARVEX.

### Si falla la descarga de zonas horarias

En la máquina de prueba la descarga de `tzdb` desde `git.eden-emu.dev` devolvió 403. Se resolvió indicando una copia local con `-DYUZU_TZDB_PATH=C:/ruta/tz`. Esa carpeta debe contener `zoneinfo/` y también archivos de zona en su raíz. Si la raíz queda vacía, la compilación falla con `-Werror` por una función sin usar en `nx_tzdb/base.h`. Tras corregir la carpeta, borra `build/externals/nx_tzdb/include` para regenerar las cabeceras.

## Ejecutar

Desde la misma terminal UCRT64:

```sh
./build/bin/tests.exe
./build/bin/tests.exe "[karvex],[shader]"
QT_PLUGIN_PATH="$PWD/build/bin/plugins" ./build/bin/eden.exe
```

Para abrir `eden.exe` fuera de MSYS2, copia junto al ejecutable `libstdc++-6.dll`, `libgcc_s_seh-1.dll` y `libwinpthread-1.dll` desde `C:\msys64\ucrt64\bin`, y define `QT_PLUGIN_PATH` apuntando a la carpeta `plugins`.

El aviso de `dxcompiler.dll` y `dxil.dll` al final del build solo afecta a Direct3D 12.

En Windows Server falta `wlanapi.dll`. Se obtiene activando la característica `WirelessNetworking`.

## Uso

- Las opciones KARVEX están en **Ajustes** dentro de la biblioteca. Se guardan en la sección `[Miscellaneous]` de `qt-config.ini`.
- **Modo de referencia** (`karvex_reference_mode=true`) apaga todas las opciones del motor a la vez.
- La vista clásica vuelve desde el menú **KARVEX → Biblioteca KARVEX** o desde **Ajustes → General → Usar vista clásica**.
- Una carpeta `user` junto a `eden.exe` mantiene configuración, cachés y partidas separadas de una instalación de Eden existente.

## Después de compilar

Sigue `PRUEBAS-PENDIENTES.md` y anota el resultado real en `PROGRESO-OPTIMIZACION.md`.
