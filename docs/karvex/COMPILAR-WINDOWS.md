# Compilar KARVEX en Windows x64

KARVEX es este fork. El código del emulador sigue siendo Eden (GPLv3 o posterior). Esta guía no promete FPS: en la máquina donde se escribió no había MSVC, SDK de Vulkan ni la Vega 8.

Sigue primero la guía upstream, que es la que manda si algo de aquí queda corto:

- `docs/Build.md` en este mismo repositorio.

## Qué no hacer

- No actives `ENABLE_UPDATE_CHECKER`. El CMake de KARVEX lo vuelve a apagar: ese actualizador descarga builds oficiales de Eden y sustituiría este fork.
- No copies `prod.keys`, firmware ni juegos al repositorio.
- No actives frame generation para “ganar FPS”. En esta edición queda apagado a propósito.
- No cambies el nombre de las carpetas de partidas.

## Herramientas

Las que pide Eden para Windows: CMake 4.5 o más nuevo si compilas el frontend Qt, Visual Studio 2022 (o el compilador que fije `docs/Build.md`), Git, el Windows SDK y el Vulkan SDK del fabricante. El driver es el Adrenalin que ya tengas; no se instala otro desde aquí.

## Configurar

Desde la raíz del repo, en un preset o carpeta de build nueva (no reutilices una caché de otro compilador):

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DENABLE_QT=ON -DENABLE_UPDATE_CHECKER=OFF
cmake --build build --config Release
```

Si `docs/Build.md` indica otro generador o `YUZU_USE_BUNDLED_QT`, usa ese. No inventes opciones que no estén en el `CMakeLists.txt`.

El título de la ventana debe salir como KARVEX porque `REPO_NAME` está fijado en `CMakeModules/GenerateSCMRev.cmake`. El ejecutable puede seguir llamándose `eden.exe`: no se renombró para no romper rutas del actualizador y de la instalación upstream.

## Después de compilar

1. Arranque en vacío: la ventana abre, Acerca de dice KARVEX basado en Eden, y no aparece un aviso de actualización.
2. Ajustes gráficos de referencia: resolución 1x, anti-aliasing None, sin FSR, frame generation off.
3. Si más adelante quieres el perfil “Mejorado”, cámbialo tú en esos mismos ajustes (SMAA y filtro FSR). No está aplicado solo.
4. Anota en `PROGRESO-OPTIMIZACION.md` el resultado real: compiló o no, y el error literal. Sin una escena repetible no hace falta apuntar FPS.
