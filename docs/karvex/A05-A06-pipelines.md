# A05–A06 · Cachés de pipeline y comandos

Auditoría de la revisión local. No hay GPU, ni `spirv-val`, ni medición. No se añade código. No se incorpora ANGLE: el árbol ya tiene claves, disco y workers.

## A05 · Tres cachés, no una

| Archivo | Qué guarda | Cabecera |
| --- | --- | --- |
| `<title_id>/vulkan.bin` | Entornos Maxwell + clave | `yuzucach` + `CACHE_VERSION` 19 (`shader_environment.cpp`, `vk_pipeline_cache.cpp`) |
| `<title_id>/vulkan_pipelines.bin` | Blob del driver (`vkGetPipelineCacheData`) | `yuzuvkch` + la misma versión 19 |
| `vulkan_static_pipelines.bin` | Pipelines fijos de blit/presente | `edenstpc` + versión 1 (`vulkan_device.cpp`) |

La de invitado y la del driver se invalidan si el magic o la versión no coinciden y se borra el binario. Al cargar gráficos se descarta la clave si los bits de estado dinámico no coinciden con el dispositivo (`PipelineCache::LoadDiskResources`). La clave es `GraphicsPipelineCacheKey` (`unique_hashes[6]` + `FixedPipelineState`); hash CityHash y `memcmp` sobre `Size()`, que recorta el estado que ya es dinámico (`fixed_pipeline_state.h`). `driver_id` / `driver_version` entran en ese prefijo. El UUID `pipelineCacheUUID` no lo lee Eden: va dentro del blob y lo valida `vkCreatePipelineCache` (`Device::CreatePipelineCache` hace `Check` y no está dentro del `catch` de E/S de `LoadVulkanPipelineCache`).

`use_vulkan_driver_pipeline_cache` sale en true. Volcado diferido: 128 pipelines o ≥30 s, hilo `VkPipelineSerialization`.

Creación de gráficos: `vkCreateGraphicsPipelines` con flags 0, más captura de estadísticas en depuración y `DESCRIPTOR_BUFFER` si aplica (`vk_graphics_pipeline.cpp`). No hay `VK_PIPELINE_CREATE_LIBRARY_*`, ni `VK_PIPELINE_COMPILE_REQUIRED`, ni `VK_KHR_pipeline_binary`. `VK_EXT_graphics_pipeline_library` no está en las listas de `vulkan_device.h`. En esta máquina no se puede saber si la Vega del 5700G la expone. Sin ese dato no se abre ruta GPL.

Estado dinámico sí: EDS1/2/3, color write, vertex input, según extensiones y `dyna_state` / `vertex_input_dynamic_state`. Lo que el driver no da queda en la clave fija.

Workers: `VkPipelineBuilder`, `hardware_concurrency - 1`, o 1 si `HasBrokenParallelShaderCompiling`. `use_asynchronous_shaders` sale en false. Si se enciende, `BuiltPipeline` puede devolver null (el draw sale en `RasterizerVulkan::PrepareDraw`) salvo RT pequeño, efectos laterales, transform feedback, rasterizer off o ≤6 índices. Con la opción apagada, `ConfigureDraw` espera `is_built` en el command buffer. No hay precompilación de estados que aún no existieron.

## A06 · Orden de comandos y macros

Empuje invitado: `DmaPusher::CallMethod` → subcanal. Maxwell 3D trata métodos ≥ `0xE00` como macros (`maxwell_3d.cpp`, `CallMacroMethod`) y luego `DrawDeferred`. No hay reordenación de draws.

`Scheduler` (`vk_scheduler.cpp`): un hilo `VulkanWorker`, cola FIFO de `CommandChunk`, ejecución en orden de inserción. Por submit, dos command buffers de un solo uso (dibujo + upload) con una barrera global de transferencias. `VK_ERROR_DEVICE_LOST` llama a `ReportLoss` y no se recupera en silencio. El worker pide prioridad `Critical` y núcleos de rendimiento (`thread.cpp`); no se cambia aquí. Un solo pool de gráficos, 4 buffers, `TRANSIENT|RESET`, reciclados por tick del `MasterSemaphore` (`vk_command_pool.cpp`, `vk_resource_pool.h`). No hay grabación paralela de buffers independientes.

Redundancia ya acotada, no fusión de draws: `UpdateGraphicsPipeline` y `UpdateDescriptorBufferChunk` no reenlazan si el objeto no cambió. Descriptores: bancos en `vk_descriptor_pool` (también por tick) o descriptor buffer con caída a sets si no cabe (`vk_graphics_pipeline.cpp`).

Macros (`macro.cpp` / `macro.h`), en este orden:

1. HLE por hash (`HLE_MACRO_LIST`: indirect, clears, bind shader, TF, etc.) si `disable_macro_hle` está en false.
2. Si no hay HLE: en x86-64, `MacroJITx64Impl` (Xbyak) salvo `disable_macro_jit` (default false, o sea JIT activo). En otras arquitecturas, `macro_engine(true)`.
3. Intérprete `MacroInterpreterImpl` como respaldo. Opcodes no cubiertos: `UNIMPLEMENTED`.

El JIT ya está en el árbol. No se consultó el issue remoto #4720 y no se sustituye este backend.

## Por qué no se toca

Sin informe de extensiones de la Vega, sin frametimes y sin regresión visual, una librería de pipelines o un planificador nuevo solo duplicaría `vk_pipeline_cache` y podría saltar o reordenar draws. ANGLE no entra al árbol.

estado: bloqueado
