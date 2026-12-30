# PROGRESO-OPTIMIZACION

Edición del prompt: **1.2** (etapa I = código, etapa II = validación en Windows). Texto en `KARVEX-PROMPT-MAESTRO.md`.
Revisión de partida: `b0af49172778b3a99fde10f8d164c0a2b88e4b00` (upstream Eden).
Rama de trabajo: `optimizacion-universal`.

Estados: no iniciado / en implementación / código implementado, pendiente de validar / validado / bloqueado / descartado.

La etapa I está implementada en lo que era viable. El código compila en Windows y pasa las pruebas unitarias. **Ningún bloque está validado en el equipo de referencia** (Ryzen 7 5700G, Vega 8) y no hay mediciones de rendimiento. La matriz está en `PRUEBAS-PENDIENTES.md`.

Cada informe de `docs/karvex/` incluye, por cambio, problema, evidencia, implementación, coste, impacto medido, riesgo y reversión.

## Resumen

| Bloque | Estado | Informe |
| --- | --- | --- |
| A00 Auditoría | código implementado, pendiente de validar | este archivo |
| A01 Vulkan y caché | código implementado, pendiente de validar | `docs/karvex/A01-A05-cache-pipelines.md` |
| A02 Memoria | código implementado, pendiente de validar | `docs/karvex/A02-A03-memoria-texturas.md` |
| A03 Texturas | código implementado, pendiente de validar | `docs/karvex/A02-A03-memoria-texturas.md` |
| A04 Shaders | código implementado, pendiente de validar | `docs/karvex/A04-shaders.md` |
| A05 Pipelines | código implementado, pendiente de validar | `docs/karvex/A01-A05-cache-pipelines.md` |
| A06 Comandos | código implementado, pendiente de validar | `docs/karvex/A06-comandos.md` |
| A07 Imagen | código implementado, pendiente de validar | `docs/karvex/A07-imagen.md` |
| A08 CPU e I/O | código implementado, pendiente de validar | `docs/karvex/A08-cpu.md` |
| A09 Input | código implementado, pendiente de validar | `docs/karvex/A09-input.md` y `A07-imagen.md` |
| A10 Biblioteca | código implementado, pendiente de validar | `docs/karvex/A10-biblioteca.md` |
| A11 Pruebas | código implementado, pendiente de validar | `PRUEBAS-PENDIENTES.md` |
| A12 Entrega | código implementado, pendiente de validar | `docs/karvex/COMPILAR-WINDOWS.md` |
| Línea B | no iniciado | — |

## Opciones

Se definen en `src/common/settings/settings.ixx`, se guardan en `[Miscellaneous]` de `qt-config.ini` y se editan en **Ajustes** de la biblioteca. El motor las lee con `Settings::KarvexValue`. Con el valor en `false` o `0` corre el camino original.

| Opción | Defecto | Efecto |
| --- | --- | --- |
| `karvex_reference_mode` | false | Anula todas las opciones del motor |
| `karvex_safe_cache` | true | Caché de shaders validada, acotada a 512 MiB y escrita por archivo temporal |
| `karvex_memory_budget` | false | Umbrales de las cachés de GPU según el presupuesto real de VRAM |
| `karvex_precise_readback` | false | Lee solo texturas modificadas, con una sola espera a la GPU |
| `karvex_cost_aware_textures` | false | Conserva texturas caras hasta presión crítica |
| `karvex_safe_recompression` | false | Con BC1/BC3, mantiene RGBA8 en ASTC pequeñas, 3D o lineales |
| `karvex_lod_bias` | 0 | Sesgo LOD extra en centésimas (−100 a 100) |
| `karvex_shader_cse` | false | Eliminación de subexpresiones comunes dentro de cada bloque IR |
| `karvex_pipeline_warmup` | false | Adapta la caché de shaders al driver actual y quita duplicados |
| `karvex_pipeline_workers` | 0 | Tope de hilos de compilación de pipelines (1–16) |
| `karvex_skip_redundant_state` | false | Omite comandos Vulkan de estado idénticos al anterior |
| `karvex_macro_verify` | false | Intérprete para macros dudosas y JIT conservador para el resto |
| `karvex_cas_sharpness` | 0 | Nitidez CAS (0–100), omitida con FSR, SGSR o ScaleForce |
| `karvex_contrast`, `karvex_saturation` | 0 | Ajuste en porcentaje (−20 a 20) |
| `karvex_exposure` | 0 | Exposición en centésimas de paso (−50 a 50) |
| `karvex_output_height` | 0 | Tope de altura del frame de presentación |
| `karvex_dynamic_output` | false | Ajuste dinámico de esa altura con histéresis |
| `karvex_frames_in_flight` | 0 | Tope de frames de presentación en vuelo (1–3) |
| `karvex_io_readahead` | false | Lectura anticipada de 128 KiB en archivos de solo lectura |
| `karvex_cpu_tuning` | false | Conserva la página de código en caché si no se invalida |
| `karvex_keep_short_presses` | false | Conserva pulsaciones entre dos lecturas del juego |
| `karvex_stick_curve` | 0 | 0 lineal, 1 precisa, 2 sensible |
| `karvex_library` | true | Biblioteca KARVEX. Independiente del modo de referencia |
| `KARVEX_X86_64_V3` (CMake) | OFF | Build x86-64-v3 con comprobación de CPU al arrancar |

### Cambios que siguen activos en modo de referencia

- Cinco correcciones del JIT de macros en `src/video_core/macro.cpp`. `disable_macro_jit` fuerza el intérprete.
- Captura de `VK_ERROR_DEVICE_LOST` en el hilo de presentación y espera acotada del fence tras la pérdida.
- `PerfStats` ya no escribe un CSV cuando no hay suficientes frames.

## A00 · Auditoría

- CPU: `src/dynarmic` y `src/core/arm/dynarmic`. No hay backend AOT.
- GPU: `src/video_core/renderer_vulkan`, `src/shader_recompiler`, presentación en `renderer_vulkan/present`.
- Entrada: `src/input_common`, `src/hid_core`, `src/core/hle/service/hid`.
- Frontend Qt en `src/yuzu`. Pruebas Catch2 en `src/tests`.
- `ENABLE_UPDATE_CHECKER` queda forzado a OFF. El ejecutable sigue llamándose `eden.exe`.
- La revisión anterior (`5985ab98a4`) compiló como línea base con el mismo toolchain.

## A01–A10 · Qué se hizo

- **A01**: validación de longitudes, recorte de registros truncados, comprobación de UUID del driver y limpieza limitada al título activo tras perder el dispositivo.
- **A02**: umbrales dinámicos con histéresis para texturas, buffers y staging. Lectura de texturas agrupada.
- **A03**: desalojo según coste, recompresión ASTC selectiva en Vulkan y OpenGL, sesgo LOD opcional.
- **A04**: pasada CSE local y simplificaciones enteras antes de la eliminación de código muerto.
- **A05**: compactación de la caché antes del precalentado y tope de workers.
- **A06**: omisión de estado redundante, correcciones del JIT de macros y pruebas diferenciales contra el intérprete.
- **A07**: pase CAS y de color, tope y ajuste dinámico de la salida, perfiles Original, Mejorado y Ligero.
- **A08**: lectura anticipada, invalidación selectiva de la página de código y build v3 opcional.
- **A09**: cola de pulsaciones cortas, curvas de stick, detección de mandos y tope de frames en vuelo.
- **A10**: biblioteca nativa sobre el modelo de `GameList`, ajustes propios, tema, icono y atribución a Eden.

## No implementado

| Propuesta | Motivo |
| --- | --- |
| `VK_EXT_graphics_pipeline_library` y `VK_KHR_pipeline_binary` | Requieren validar extensiones y tiempos en la Vega 8 |
| Caché de SPIR-V en disco | Depende del perfil del driver |
| Ruta UMA | Excluida por el prompt |
| Actualización parcial de ASTC, BC7 | PR #4909 ausente; riesgo de coherencia sin caso reproducible |
| SPIRV-Tools y CSE global | Dependencia y coste nuevos sin un problema medido |
| Grabación paralela o fusión de draws | El scheduler es secuencial y reordenar está prohibido |
| Polaridad del carry en restas de macros | Sin referencia de hardware concluyente |
| Caché JIT compartida, PGO | Diseño nuevo o proceso de laboratorio |
| Remapeo de mando propio | Se reutiliza el diálogo de Eden |

## A11 · Pruebas

Entorno: VM Windows Server 2022 sin GPU, MSYS2 UCRT64, GCC 16.2.0, CMake 4.5.2, Ninja, Release, `ENABLE_WERROR=ON`.

| Prueba | Resultado |
| --- | --- |
| `cmake --build build --target yuzu tests` | PASS |
| `tests.exe` | PASS, 148 casos (65 nuevos) |
| `python tools/karvex/test_frametimes.py` | PASS, 4 pruebas |
| `glslangValidator` y `spirv-val` sobre `vulkan_karvex_grade.frag` | PASS |
| Arranque, ajustes, guardado y cambio de vista con biblioteca vacía | PASS |
| Build `KARVEX_X86_64_V3=ON` | PASS parcial: enlazó y la ventana abrió en la VM. Falta Zen 3 |
| Build clang-cl | BLOQUEADO en la VM: no hay clang-cl ni Visual Studio |
| 20 arranques y cierres | PASS |
| Filtro Bicúbico y resolución 5x al guardar | PASS |
| Escala Qt 1.5 y 2 en la VM 1024×768 | PASS parcial: ver `PRUEBAS-PENDIENTES.md` |
| Vulkan en la VM | BLOQUEADO: no hay driver Vulkan y el frontend pasó a OpenGL |
| Juegos, mando, Validation Layers, frametimes, Vega 8 | NO EJECUTADO |

Esto es evidencia parcial. No se declara ausencia de bugs.

## A12 · Entrega

Candidata de etapa I. No es una build certificada y no se publicó ningún binario. Guía en `docs/karvex/COMPILAR-WINDOWS.md`.

### Mapa de archivos

- Ajustes: `src/common/settings/settings.ixx`, `settings_common.ixx`, `settings.cpp`, `src/frontend_common/config.cpp`.
- Nuevos: `src/{video_core,shader_recompiler,core,hid_core,input_common,yuzu,tests}/karvex/`, `src/video_core/host_shaders/vulkan_karvex_grade.frag`, `CMakeModules/KarvexTuning.cmake`, `tools/karvex/`.
- Modificados en GPU: cachés de buffers y texturas, `shader_environment.cpp`, `macro.cpp`, `vulkan_device.cpp`, `vk_pipeline_cache.cpp`, `vk_rasterizer.cpp`, `vk_state_tracker.cpp`, `vk_present_manager.cpp`, `vk_swapchain.cpp` y la ruta de presentación.
- Modificados en el resto: `translate_program.cpp`, `arm_dynarmic_32/64`, `vfs_real.cpp`, `perf_stats.cpp`, servicios HID, `emulated_controller.cpp`, `emulated_devices.cpp`, `input_converter.cpp`, `main_window.cpp`, `about_dialog.cpp`, `configure_graphics.cpp`.
- Retirados: `docs/karvex/A01-cache.md`, `A03-texturas.md` y `A05-A06-pipelines.md`, sustituidos por los informes nuevos.
- Marca: `CMakeModules/GenerateSCMRev.cmake`, `dist/karvex.ico`, `dist/qt_themes/karvex/`.

### Dependencias y licencias

No se añadieron dependencias externas. El código nuevo es GPL-3.0-or-later. El tema deriva de QDarkStyle (MIT). `tools/karvex/frametimes.py` solo usa la biblioteca estándar de Python.

## Línea B

Estado: **no iniciado**. Irá en una rama distinta cuando se pida.

## Ideas siguientes

Todas son hipótesis sin medir.

| Idea | Prioridad | Esfuerzo | Impacto esperado | Riesgo | Condición previa |
| --- | --- | --- | --- | --- | --- |
| Elegir qué opciones KARVEX activar por defecto | Alta | Bajo | Mejor configuración inicial | Bajo | Mediciones A/B en Vega 8 |
| Aclarar la polaridad del carry en restas de macros | Alta | Medio | Menos divergencias JIT/intérprete | Medio | Referencia de hardware o macros reales |
| Añadir una prueba de emisión SPIR-V tras CSE | Media | Bajo | Detectar SPIR-V inválido antes de jugar | Bajo | Un `Environment` de prueba |
| Limitar las tablas de etiquetas del JIT de macros | Media | Bajo | Menos memoria por macro compilada | Medio | Revisar el PR #4720 de Eden |
| Usar tiempo de GPU para la salida dinámica | Media | Medio | Menos cambios de escalón innecesarios | Medio | Timestamps Vulkan medidos |
| Cablear `SpirvOptimizeMode` con SPIRV-Tools | Baja | Medio | Shaders algo más cortos | Medio | Medir tiempo de compilación y de GPU |
| Ruta con graphics pipeline library | Baja | Alto | Menos tirones en primera compilación | Alto | Confirmar la extensión en el driver de la Vega 8 |
