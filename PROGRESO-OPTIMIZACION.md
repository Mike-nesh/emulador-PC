# PROGRESO-OPTIMIZACION

Revisión auditada: `master` @ `b0af49172778b3a99fde10f8d164c0a2b88e4b00` (upstream Eden) más el commit de marca de este checkpoint.
Procedencia: copia de `git.eden-emu.dev/eden-emu/eden` en `Mike-nesh/emulador-PC`.
Entorno de esta pasada: auditoría de código. No hay Windows, MSVC, Vulkan SDK, GPU Vega 8 ni juegos. Por eso no hay FPS, frametimes ni “PASS” de imagen.

Estados: no iniciado / en curso / verificado / bloqueado / descartado.

## Regla de este checkpoint

No se reescribió el motor. Eden en esta revisión ya tiene la mayoría de las palancas que el prompt pide como producto (Vulkan, FSR/SGSR, SMAA/FXAA, anisotropía, ASTC CPU/GPU/async, recompresión BC1/BC3, caché de pipelines en disco, pacing, VRAM conservative/aggressive, precisión de GPU). Activar cambios de semántica sin compilar y sin medir habría violado el propio prompt.

La línea B (AOT) no se ha empezado. El prompt la separa de la línea A y prohíbe mezclarla.

## A00 · Auditoría

Estado: **en curso** (mapa hecho; línea base de compilación **bloqueado**).

- `CMakeLists.txt` presente. Frontend Qt en `src/yuzu`, línea de comandos en `src/yuzu_cmd`, Android en `src/android`.
- CPU: `src/dynarmic`, ajustes en `src/common/settings` (`CpuBackend::Dynarmic`). No hay backend AOT integrado en esta revisión.
- GPU: `src/video_core/renderer_vulkan`, `src/shader_recompiler`. Presentación con FSR en `video_core/renderer_vulkan/present/fsr.cpp` y SGSR en `sgsr.cpp`.
- Texturas: `AstcDecodeMode` = Cpu / Gpu / CpuAsynchronous. `AstcRecompression` = Uncompressed / Bc1 / Bc3. Unswizzle por tamaño en `GpuUnswizzle*`.
- Caché: `use_disk_shader_cache` y cabecera de versión en `src/video_core/shader_environment.cpp` (magic + `cache_version`; si no coinciden, no se reutiliza el binario).
- Entrada: subsistema SDL/Qt ya usado por el frontend. No se añadió polling de 1 kHz ni mapas de firmware.
- Biblioteca: `GameListMode` ya tiene TreeView, GridView y CarouselView. No se sustituyó el frontend por otra app.
- Pruebas: `src/tests` existe. No se ejecutaron aquí.
- Actualizador oficial: opción `ENABLE_UPDATE_CHECKER`, ya venía en OFF. Este checkpoint la fuerza a OFF para que un binario oficial de Eden no reemplace el fork. El actualizador de Windows busca `eden.exe`; no se renombró el ejecutable (rompería ese camino y las rutas de instalación).
- Nombre visible: `REPO_NAME` pasa a `KARVEX` en `CMakeModules/GenerateSCMRev.cmake`. Eso alimenta `g_build_name` (título de ventana). No se renombraron paquetes `org.yuzu`, rutas de guardado, cabeceras SPDX ni APIs.

Comandos de línea base (no ejecutados en esta máquina): ver `docs/karvex/COMPILAR-WINDOWS.md`.

## A01 · Vulkan y caché

Estado: **en curso**. No compilado aquí. Cambios de robustez, sin ruta nueva de GPU:

- `vulkan_pipelines.bin` y `vulkan_static_pipelines.bin` se escriben a `.tmp` y luego se renombran. Un corte ya no trunca el archivo bueno al abrir.
- Al cargar, el blob del driver se acepta solo si vendor, device y `pipelineCacheUUID` coinciden con el dispositivo. Si el driver lo rechaza, se borra ese binario y se crea caché vacía. No se tocan partidas ni `vulkan.bin` del código Maxwell.
- `vulkan.bin` (código invitado) sigue en append. Si el último registro está cortado o `num_envs` no está entre 1 y 6, se recorta el archivo hasta el último registro bueno. Ya no se borra la caché entera por un corte.
- `VK_ERROR_DEVICE_LOST` sigue en el log crítico de Eden. No se borra la caché en cada cuelgue: un device lost no prueba que el archivo esté mal. La escritura atómica cubre el corte a mitad de guardado.
- Siguen sin usarse `VK_EXT_graphics_pipeline_library` y `VK_KHR_pipeline_binary`. Sin la lista de extensiones de la Vega no se encienden.

## A02 · Memoria

Estado: **bloqueado**. Ya existe `VramUsageMode` (Conservative / Aggressive). No hay ruta UMA; no se va a añadir. Readbacks y barreras no se tocan sin un caso reproducible.

## A03 · Texturas

Estado: **bloqueado** como mejora nueva. Las opciones reales ya están en ajustes gráficos: método ASTC y recompresión BC1/BC3. BC1/BC3 no es sin pérdida; el valor por defecto de recompresión sigue siendo el de Eden (`Uncompressed`). No se fuerza anisotropía.

## A04 · Maxwell a SPIR-V

Estado: **bloqueado**. `SpirvOptimizeMode` ya existe (Never / OnLoad / Always). No se añadieron pasadas fast-math ni wave32. Sin `spirv-val` ejecutado aquí, no hay shader nuevo.

## A05 · Pipelines

Estado: **bloqueado**. La caché de pipelines de Vulkan sigue siendo la de Eden (`vk_pipeline_cache`). No se vendió precompilación total ni se copia ANGLE.

## A06 · Comandos

Estado: **bloqueado**. El scheduler y las macros siguen en `video_core`. No se reordenaron draws.

## A07 · Imagen y ritmo

Estado: **en curso**. No hay modo automático al arrancar. El menú **KARVEX → Visual profile** escribe opciones que ya existían. No cambia la velocidad del juego. Cada perfil apaga `frame_gen`.

| Perfil | Qué escribe |
| --- | --- |
| Original — 1x, no AA | `resolution_setup=Res1X`, `anti_aliasing=None`, `scaling_filter=NearestNeighbor`, nitidez FSR 25 |
| Enhanced — SMAA + FSR, 1x | `Res1X`, `Smaa`, `Fsr`, nitidez FSR 25. No sube la resolución interna. |
| Light — 3/4, no AA | `Res3_4X`, `None`, `NearestNeighbor`. Baja calidad a propósito. No es el valor por defecto. |

El arranque sigue con los valores guardados del usuario. Eden ya nace en 1x / None / Nearest / `frame_gen=false`. No hay cifras de FPS. 1080p de salida no es 1080p interno. No compilado en esta máquina.

## A08 · CPU e I/O

Estado: **bloqueado**. Dynarmic se mantiene. Los interruptores `cpuopt_unsafe_*` siguen como los dejó Eden; no se desactivan comprobaciones “para ir más rápido”. No hay build PGO/LTO medida. No hay binario AVX2 separado.

## A09 · Input

Estado: **bloqueado** en laboratorio. No se detectó el GameSir desde aquí (no hay dispositivo). No hay turbo, macros ni cambio de firmware. El texto de “Bypass Steam Input” ahora dice KARVEX; el comportamiento no cambia.

## A10 · Biblioteca y marca

Estado: **en curso** (tema y menú añadidos; biblioteca nueva no sustituida; no compilado).

Hecho:

- Título de producto `KARVEX` vía `REPO_NAME`.
- Ventana de render, menú Acerca de, diálogos de pregunta y el texto About: “KARVEX … based on Eden”, licencia y aviso de juegos obtenidos legalmente se conservan.
- Enlaces del About siguen apuntando al proyecto Eden (atribución). El color de esos enlaces pasa a `#FFB454`.
- Tema Qt `KARVEX` (`dist/qt_themes/karvex/`, id `karvex`). Es QDarkStyle con paleta grafito/ámbar. Tema por defecto del fork. Quien ya guardó otro tema lo conserva. Licencia MIT del stylesheet original.
- Menú KARVEX con los tres perfiles visuales. La cuadrícula, lista y carrusel de Eden siguen siendo la biblioteca.
- Icono geométrico propio en `dist/karvex.ico` (grafito `#171A1E`, ámbar `#FFB454`). Lo usan la ventana Qt y los `.rc` de Windows. `dist/eden.ico` se queda en el árbol y ya no es el icono del ejecutable.

No hecho, y no se finge:

- Pantallas nuevas de héroe, ficha y pie de mando. No se reescribió el frontend. La biblioteca que ya trae Eden (lista, cuadrícula, carrusel) sigue siendo la biblioteca.
- No se hizo reemplazo masivo de la cadena “Eden” en copyrights, rutas, red ni el perfil NAND `"Eden"`.
- La ventana no se abrió aquí. No hay PASS visual.

## A11 · Pruebas

Estado: **bloqueado**.

| Prueba | Resultado |
| --- | --- |
| Compilación Windows Release | NO EJECUTADO |
| Tests de `src/tests` | NO EJECUTADO |
| spirv-val / Validation Layers | NO EJECUTADO |
| Vega 8, frametime, 1% low | NO EJECUTADO |
| Equivalencia visual | NO EJECUTADO |

No se declara “sin bugs”.

## A12 · Entrega

Estado: **en curso**. Este archivo es el informe. La guía de compilación está en `docs/karvex/COMPILAR-WINDOWS.md`. No hay binario Release.

### Archivos tocados

- `CMakeLists.txt` — el actualizador oficial no puede quedar encendido.
- `CMakeModules/GenerateSCMRev.cmake` — nombre visible KARVEX.
- `src/yuzu/aboutdialog.ui`, `src/yuzu/main.ui`
- `src/yuzu/bootmanager.cpp`
- `src/yuzu/configuration/configure_general.cpp`
- `src/yuzu/configuration/configure_motion_touch.cpp`
- `src/yuzu/configuration/configure_player_assignment.cpp`
- `src/yuzu/multiplayer/lobby.cpp`
- `src/yuzu_cmd/emu_window/emu_window_sdl3_vk.cpp`
- `src/yuzu_cmd/emu_window/emu_window_sdl3_null.cpp`
- `src/qt_common/config/uisettings.h`, `src/qt_common/config/uisettings.cpp` — tema `karvex` por defecto.
- `src/yuzu/main_window.cpp` — menú de perfiles y color de enlace ámbar.
- `dist/qt_themes/karvex/` — stylesheet MIT recoloreado.
- `docs/karvex/A01-cache.md`, `A03-texturas.md`, `A05-A06-pipelines.md`, `A08-cpu.md`, `A09-input.md` — lectura de código, sin parche de motor.
- `PROGRESO-OPTIMIZACION.md`
- `docs/karvex/COMPILAR-WINDOWS.md`
- `dist/karvex.ico` — marca geométrica. `dist/eden.ico` no se borra.
- `src/yuzu/yuzu.qrc`, `src/yuzu/yuzu.rc`, `src/yuzu_cmd/yuzu.rc`, `src/dedicated_room/yuzu_room.rc`
- `src/video_core/shader_environment.cpp` — un registro cortado ya no borra `vulkan.bin` entero.
- `src/video_core/renderer_vulkan/vk_pipeline_cache.cpp` — escritura atómica y UUID del blob.
- `src/video_core/vulkan_common/vulkan_device.cpp`, `vulkan_device.h` — la caché estática usa la misma regla.

Nada de `shader_recompiler` ni `dynarmic` se modificó. No hay pasada nueva de SPIR-V.

## Línea B

Estado: **no iniciado**. Rama distinta, cuando se pida aparte y después de una línea base que compile.

## Ideas siguientes (hipótesis, no medidas)

1. En el 5700G, volcar `VkPhysicalDeviceProperties` y extensiones reales antes de tocar cachés. Esfuerzo bajo, riesgo bajo.
2. Medir un mismo homebrew con caché fría y caliente, pacing Target_Auto, VSync Fifo. Esfuerzo medio, sin eso no hay A07.
3. Probar SMAA + FSR a resolución 1x contra NearestNeighbor y anotar shimmering del texto. Esfuerzo medio.
4. Abrir la ventana con el tema `karvex` ya registrado y, si falla el `.qss`, volver a Dark Colorful. Esfuerzo bajo. La ventana no se abrió aquí.
5. No subir `resolution_setup` por encima de 1x en Vega 8 hasta ver VRAM. Prioridad alta como precaución, no como parche.
6. Revisar si `ENABLE_UPDATE_CHECKER` se cuela por un preset de CI upstream antes de publicar cualquier build. Esfuerzo bajo.
7. Dejar la línea B fuera hasta que Dynarmic en Release sea la referencia medida.
8. Icono propio en `dist/qt_themes`, sin reutilizar el mark de Eden como si fuera la marca nueva.
