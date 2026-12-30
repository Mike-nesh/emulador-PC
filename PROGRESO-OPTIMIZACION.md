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

Estado: **bloqueado** para código nuevo. Lo auditado ya cubre la invalidación por versión de traductor. No se reimplementó. Falta comprobar en el 5700G si el driver Vega expone `VK_EXT_graphics_pipeline_library`, `VK_EXT_memory_budget` y `VK_KHR_pipeline_binary`. Sin ese informe no se activa ninguna ruta nueva.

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

Estado: **descartado** como modo automático. Perfil por defecto = comportamiento actual de Eden (resolución 1x, filtro NearestNeighbor, anti-aliasing None, FSR sharpness 25 en escritorio, `frame_gen` en false).

Equivalencia manual, solo si el usuario la elige en los ajustes que ya existen:

| Perfil | Qué tocar (no se aplica solo) |
| --- | --- |
| Original | Dejar resolución 1x, anti-aliasing None, no activar FSR ni frame generation. |
| Mejorado | Anti-aliasing SMAA y filtro de ventana FSR. No subir la resolución interna a la vez si la Vega 8 se queda sin margen. No sumar otro sharpen encima de FSR. |
| Ligero | Bajar `resolution_setup` (por ejemplo 3/4 o 1/2) y dejar anti-aliasing en None. Es una pérdida de calidad explícita, no un valor por defecto. |

`frame_gen` permanece en el código upstream y **apagado**. Esta edición no lo documenta como función de KARVEX y no lo enciende.

No hay cifras de FPS. 1080p de salida no es 1080p interno.

## A08 · CPU e I/O

Estado: **bloqueado**. Dynarmic se mantiene. Los interruptores `cpuopt_unsafe_*` siguen como los dejó Eden; no se desactivan comprobaciones “para ir más rápido”. No hay build PGO/LTO medida. No hay binario AVX2 separado.

## A09 · Input

Estado: **bloqueado** en laboratorio. No se detectó el GameSir desde aquí (no hay dispositivo). No hay turbo, macros ni cambio de firmware. El texto de “Bypass Steam Input” ahora dice KARVEX; el comportamiento no cambia.

## A10 · Biblioteca y marca

Estado: **en curso** (marca visible hecha; biblioteca nueva **no iniciada**).

Hecho:

- Título de producto `KARVEX` vía `REPO_NAME`.
- Ventana de render, menú Acerca de, diálogos de pregunta y el texto About: “KARVEX … based on Eden”, licencia y aviso de juegos obtenidos legalmente se conservan.
- Enlaces del About siguen apuntando al proyecto Eden (atribución). El color de esos enlaces pasa a `#FFB454`.
- No se hizo reemplazo masivo de la cadena “Eden” en copyrights, rutas, red ni el nombre del usuario de NAND por defecto (`new_user_dialog` sigue creando el perfil `"Eden"` para no tocar partidas).

No hecho, y no se finge:

- Pantallas nuevas de héroe, ficha y ajustes propios. La cuadrícula/carrusel que ya trae Eden sigue siendo la biblioteca.
- Icono geométrico nuevo. Sigue el icono de Eden hasta diseñar uno que no copie el logotipo upstream.
- Tema Qt completo grafito/ámbar. Hace falta un `style.qss` registrado en `UISettings::themes` y en los `.qrc`; no se duplicó un tema de 20–50 KB sin poder abrir la ventana.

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
- `src/yuzu/main_window.cpp`
- `src/yuzu/configuration/configure_general.cpp`
- `src/yuzu/configuration/configure_motion_touch.cpp`
- `src/yuzu/configuration/configure_player_assignment.cpp`
- `src/yuzu/multiplayer/lobby.cpp` — apodo por defecto vacío pasa a KARVEX, no es un protocolo de red.
- `src/yuzu_cmd/emu_window/emu_window_sdl3_vk.cpp`
- `src/yuzu_cmd/emu_window/emu_window_sdl3_null.cpp`
- `PROGRESO-OPTIMIZACION.md`
- `docs/karvex/COMPILAR-WINDOWS.md`

Nada de `shader_recompiler`, `video_core` ni `dynarmic` se modificó.

## Línea B

Estado: **no iniciado**. Rama distinta, cuando se pida aparte y después de una línea base que compile.

## Ideas siguientes (hipótesis, no medidas)

1. En el 5700G, volcar `VkPhysicalDeviceProperties` y extensiones reales antes de tocar cachés. Esfuerzo bajo, riesgo bajo.
2. Medir un mismo homebrew con caché fría y caliente, pacing Target_Auto, VSync Fifo. Esfuerzo medio, sin eso no hay A07.
3. Probar SMAA + FSR a resolución 1x contra NearestNeighbor y anotar shimmering del texto. Esfuerzo medio.
4. Tema `karvex` como copia de `default_dark` con acento `#FFB454`, solo si la ventana abre. Esfuerzo medio, riesgo bajo si el tema anterior sigue seleccionable.
5. No subir `resolution_setup` por encima de 1x en Vega 8 hasta ver VRAM. Prioridad alta como precaución, no como parche.
6. Revisar si `ENABLE_UPDATE_CHECKER` se cuela por un preset de CI upstream antes de publicar cualquier build. Esfuerzo bajo.
7. Dejar la línea B fuera hasta que Dynarmic en Release sea la referencia medida.
8. Icono propio en `dist/qt_themes`, sin reutilizar el mark de Eden como si fuera la marca nueva.
