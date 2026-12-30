# PROGRESO-OPTIMIZACION

Edición del prompt: **1.2** (etapa I = código, etapa II = Windows). El texto está en `KARVEX-PROMPT-MAESTRO.md`.
Revisión de partida: `master` @ `b0af49172778b3a99fde10f8d164c0a2b88e4b00` (upstream Eden).
Rama: `optimizacion-universal`.
Entorno de la etapa I: sin Windows, sin MSVC, sin Vulkan SDK y sin Vega 8. Por eso no hay FPS ni PASS.

Estados: no iniciado / en implementación / código implementado, pendiente de validar / validado / bloqueado / descartado.

La línea B no se inicia. El prompt 1.2 la deja fuera hasta una orden explícita.

## A01 · Vulkan y caché

Estado: **código implementado, pendiente de validar**.

- Escritura del blob del driver y de la caché estática por archivo temporal y rename.
- El blob solo se carga si vendor, device y `pipelineCacheUUID` coinciden. Si el driver lo rechaza, se borra ese binario y se crea uno vacío.
- `vulkan.bin` recorta un registro cortado en lugar de borrar el archivo. Tope de crecimiento: 512 MiB. No se tocan partidas ni configuración.
- Al crear el dispositivo se registra en el log si existen `VK_EXT_memory_budget`, `VK_EXT_graphics_pipeline_library` y `VK_KHR_pipeline_binary`. Las dos últimas no se activan.
- `VK_ERROR_DEVICE_LOST` sigue siendo error crítico. Además se descartan `vulkan_pipelines.bin` y `vulkan_static_pipelines.bin`. El código Maxwell en `vulkan.bin` se conserva.

Matriz: `PRUEBAS-PENDIENTES.md`.

## A00 · Auditoría

Estado: **código implementado, pendiente de validar** (mapa hecho; la compilación Windows queda en la etapa II).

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

Estado: **código implementado, pendiente de validar**. Lo auditado ya estaba en Eden y se dejó. El prompt 1.2 no autoriza una ruta UMA. `VramUsageMode` (Conservative / Aggressive) y `VK_EXT_memory_budget` (solo el flag de VMA) siguen como estaban. No hay gestor paralelo.

## A03 · Texturas

Estado: **código implementado, pendiente de validar** (el código es el de Eden; no hay parche nuevo).

`AstcDecodeMode`, `AstcRecompression` (defecto `Uncompressed`), anisotropía `Automatic` y el unswizzle GPU apagado siguen igual. No se fuerza BC1/BC3 ni 16x. Una actualización parcial de ASTC no está en esta revisión y no se añadió a ciegas: cambiaría la coherencia de texturas sin un caso que reproducir. Detalle en `docs/karvex/A03-texturas.md`.

## A04 · Maxwell a SPIR-V

Estado: **código implementado, pendiente de validar** (el código es el de Eden). `SpirvOptimizeMode` ya existe (Never / OnLoad / Always). No hay pasada nueva: el prompt solo la permite ante un problema verificable, y aquí no hay `spirv-val` ni un shader que falle. Fast-math y wave32 no se añaden.

## A05 · Pipelines

Estado: **código implementado, pendiente de validar** (el código es el de Eden). Claves, disco y workers ya están. No se copió ANGLE. GPL no se enciende: solo se anota si el driver lo expone. Detalle en `docs/karvex/A05-A06-pipelines.md`.

## A06 · Comandos

Estado: **código implementado, pendiente de validar** (el código es el de Eden). El scheduler sigue en orden. Las macros ya tienen HLE, JIT x86-64 e intérprete. No se reordenaron draws.

## A07 · Imagen y ritmo

Estado: **código implementado, pendiente de validar**. El menú KARVEX escribe opciones que ya existían. No cambia la velocidad. Cada perfil apaga `frame_gen`. No compilado.

| Perfil | Qué escribe |
| --- | --- |
| Original — 1x, no AA | `resolution_setup=Res1X`, `anti_aliasing=None`, `scaling_filter=NearestNeighbor`, nitidez FSR 25 |
| Enhanced — SMAA + FSR, 1x | `Res1X`, `Smaa`, `Fsr`, nitidez FSR 25. No sube la resolución interna. |
| Light — 3/4, no AA | `Res3_4X`, `None`, `NearestNeighbor`. Baja calidad a propósito. No es el valor por defecto. |

El arranque sigue con los valores guardados del usuario. Eden ya nace en 1x / None / Nearest / `frame_gen=false`. No hay cifras de FPS. 1080p de salida no es 1080p interno. No compilado en esta máquina.

## A08 · CPU e I/O

Estado: **código implementado, pendiente de validar** (el código es el de Eden). Dynarmic se mantiene. Los `cpuopt_unsafe_*` no se tocaron. No hay PGO ni binario AVX2: el prompt exige fallback y medición, y no hay toolchain Windows en esta etapa. Detalle en `docs/karvex/A08-cpu.md`.

## A09 · Input

Estado: **código implementado, pendiente de validar** (el código es el de Eden). Pump, deadzone, calibración y bypass de Steam Input ya existían. No hay turbo, macros ni cambio de firmware. El GameSir no está en esta máquina. Detalle en `docs/karvex/A09-input.md`.

## A10 · Biblioteca y marca

Estado: **código implementado, pendiente de validar**. No hay una segunda biblioteca: lista, cuadrícula, carrusel, favoritos, búsqueda y ficha ya están en el frontend de Eden y siguen conectados a los juegos locales. Un héroe paralelo habría sido una pantalla desconectada.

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

Estado: **código implementado, pendiente de validar** como matriz. Los casos están en `PRUEBAS-PENDIENTES.md`. Ninguno se ejecutó.

| Prueba | Resultado |
| --- | --- |
| Compilación Windows Release | NO EJECUTADO |
| Tests de `src/tests` | NO EJECUTADO |
| spirv-val / Validation Layers | NO EJECUTADO |
| Vega 8, frametime, 1% low | NO EJECUTADO |
| Equivalencia visual | NO EJECUTADO |

No se declara “sin bugs”.

## A12 · Entrega

Estado: **código implementado, pendiente de validar**. Candidata de etapa I. No es una build certificada. No hay binario Release. Guía: `docs/karvex/COMPILAR-WINDOWS.md`. Matriz: `PRUEBAS-PENDIENTES.md`.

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
- `PRUEBAS-PENDIENTES.md` — matriz de la etapa II. Nada ejecutado.
- `KARVEX-PROMPT-MAESTRO.md` — edición 1.2.
- `dist/karvex.ico` — marca geométrica. `dist/eden.ico` no se borra.
- `src/yuzu/yuzu.qrc`, `src/yuzu/yuzu.rc`, `src/yuzu_cmd/yuzu.rc`, `src/dedicated_room/yuzu_room.rc`
- `src/video_core/shader_environment.cpp` — un registro cortado ya no borra `vulkan.bin` entero.
- `src/video_core/renderer_vulkan/vk_pipeline_cache.cpp` — escritura atómica y UUID del blob.
- `src/video_core/vulkan_common/vulkan_device.cpp`, `vulkan_device.h` — la caché estática usa la misma regla.

Nada de `shader_recompiler` ni `dynarmic` se modificó. No hay pasada nueva de SPIR-V.

## Línea B

Estado: **no iniciado**. Rama distinta, cuando se pida aparte y después de una línea base que compile.

## Ideas siguientes (hipótesis, no medidas)

1. En el log de arranque de la Vega, anotar los tres flags ya impresos (`memory_budget`, `graphics_pipeline_library`, `pipeline_binary`) antes de activar cualquiera. Esfuerzo bajo.
2. Medir un mismo homebrew con caché fría y caliente, pacing Target_Auto, VSync Fifo. Esfuerzo medio, sin eso no hay A07.
3. Probar SMAA + FSR a resolución 1x contra NearestNeighbor y anotar shimmering del texto. Esfuerzo medio.
4. Abrir la ventana con el tema `karvex` ya registrado y, si falla el `.qss`, volver a Dark Colorful. Esfuerzo bajo. La ventana no se abrió aquí.
5. No subir `resolution_setup` por encima de 1x en Vega 8 hasta ver VRAM. Prioridad alta como precaución, no como parche.
6. Revisar si `ENABLE_UPDATE_CHECKER` se cuela por un preset de CI upstream antes de publicar cualquier build. Esfuerzo bajo.
7. Dejar la línea B fuera hasta que Dynarmic en Release sea la referencia medida.
8. Icono propio en `dist/qt_themes`, sin reutilizar el mark de Eden como si fuera la marca nueva.
