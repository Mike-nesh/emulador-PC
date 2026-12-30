# A01 — Cachés de shader y pipeline Vulkan

Auditoría de código (rama local). Sin ejecución GPU. No se midió tiempo ni FPS.

Hay cuatro almacenes distintos. No comparten formato ni criterio de invalidación.

## 1. Caché invitada en RAM

`VideoCommon::ShaderCache` (`src/video_core/shader_cache.h`, `shader_cache.cpp`). `Vulkan::PipelineCache` hereda de ella.

- Clave de búsqueda: `VAddr` de inicio del shader (`lookup_cache`).
- `ShaderInfo::unique_hash`: `GenericEnvironment::Analyze` / `CalculateHash` = `Common::CityHash64` del código Maxwell (`shader_environment.cpp`).
- Tamaño: `TryFindSize` (tope `MAXIMUM_SIZE` = 1 MiB) o CFG si no hay `EXIT`/`BRA` propio.
- Invalidación de memoria invitada: `InvalidateRegion`, `OnCacheInvalidation`, `SyncGuestHost`. Páginas de 16 KiB (`YUZU_PAGEBITS` = 14). `RasterizerVulkan` las llama en escrituras/copias.
- No borra `graphics_cache` ni `compute_cache`. Una escritura cambia el hash y la clave de pipeline; la entrada vieja queda en el mapa, indexada por el hash anterior.

## 2. Disco invitado (no es SPIR-V)

Ruta: `EdenPath::ShaderDir` (`shader/`) / `{title_id:016x}` / `vulkan.bin`.

- Alta: `PipelineCache::LoadDiskResources`, solo si el frontend llama con `Settings::values.use_disk_shader_cache` (default true). Sitios: `qt_common/render/emu_thread.cpp`, `yuzu_cmd/yuzu.cpp`, `android/.../native.cpp`.
- Formato: `VideoCommon::SerializePipeline` / `LoadPipelines` (`shader_environment.cpp`).
- Cabecera: `MAGIC_NUMBER` = `yuzucach` (8 bytes) + `u32` versión. Vulkan usa `CACHE_VERSION` = 19 (`vk_pipeline_cache.cpp`). OpenGL reutiliza el mismo magic con `CACHE_VERSION` = 15 y `opengl.bin`; archivos distintos.
- Cuerpo: `GenericEnvironment::Serialize` — código Maxwell, tipos/formatos de textura, cbuf, reemplazos, SPH o workgroup. Luego la clave completa (`sizeof`).
- No se serializa IR ni SPIR-V. Al cargar se vuelve a ejecutar `TranslateProgram` + `Shader::Backend::SPIRV::EmitSPIRV` + `BuildShader`.
- `CanBeSerialized()` exige `!has_unbound_instructions`. Si falla, no se appendea esa entrada.
- Magic o versión distintos: se borra el archivo y se sigue vacío. Excepción `ios`: se borra el archivo.
- Append (`ios::app`), sin archivo temporal ni rename. Un corte a mitad de entrada deja el fichero; el siguiente load puede borrar todo si la lectura falla.
- Sin tope de disco ni poda de entradas viejas.

Claves:

- Gráfica: `GraphicsPipelineCacheKey` = `unique_hashes[6]` + `FixedPipelineState`. Igualdad por `memcmp` de `Size()` (prefijo; con XFB es el struct entero).
- `FixedPipelineState::Refresh` copia `driver_id` (`VkDriverIdKHR` vía `Device::GetDriverID`) y `driver_version` (`Device::GetDriverVersion` = `driverVersion`). Esos campos entran en `Size()`. Cambiar de driver o de versión no encuentra la pipeline en runtime.
- `LoadDiskResources` no compara `driver_id`/`driver_version` al leer. Recompila y mete la pipeline bajo la clave guardada. Si el driver cambió, esa entrada no se usa y tampoco se borra.
- Sí descarta (sin borrar del archivo) entradas cuyo dynamic state, `dynamic_vertex_input`, provoking-vertex last o XFB+provoking no coinciden con `DynamicFeatures` actuales.
- Cómputo: `ComputePipelineCacheKey` = hash + `shared_memory_size` + `workgroup_size`. Sin driver, vendor ni device. Se recompila con el perfil actual.

`use_disk_shader_cache` == false: no se llama `LoadDiskResources`, `pipeline_cache_filename` queda vacío y no hay persistencia (ni de `vulkan.bin` ni del blob del driver).

## 3. SPIR-V

Efímero. `EmitSPIRV` → `BuildShader` (`vk_shader_util.cpp`) → `vkCreateShaderModule`. El módulo no se guarda para la siguiente sesión.

Volcados opcionales, no caché:

- `Device::SaveShader`: solo si hay `NsightAftermathTracker`.
- `GPU::Logging::DumpSpirvShader`: si `gpu_log_shader_dumps`, escribe `{program}_{hash}.spv` en `DumpDir`.
- `dump_guest_shaders`: vuelca código invitado (`Environment::Dump`), no SPIR-V.

Perfil de emisión (`Shader::Profile` / `HostTranslateInfo` en el ctor de `PipelineCache`) depende del device y de `VkDriverId` (bugs de SPIR-V por driver). No entra en el nombre del archivo.

## 4. Pipeline cache del driver

`VkPipelineCache` de pipelines de juego.

- Flag: `use_vulkan_driver_pipeline_cache` (default true). Si el disco invitado está apagado, este flag no llega a ejecutarse (véase arriba).
- Archivo: mismo directorio de título, `vulkan_pipelines.bin`.
- Magic `VULKAN_CACHE_MAGIC_NUMBER` = `yuzuvkch` + la misma `CACHE_VERSION` 19. Luego el blob de `vk::PipelineCache::Read` (`vkGetPipelineCacheData`).
- Carga: `LoadVulkanPipelineCache` → `Device::CreatePipelineCache` (`flags` = 0, `pInitialData` = blob). `vk::Check`: cualquier resultado ≠ `VK_SUCCESS` lanza `vk::Exception`. No hay reintento con caché vacía.
- Escritura: `SerializeVulkanPipelineCache` (truncado, no atómico). Destructor, fin de `LoadDiskResources`, y `QueueVulkanPipelineCacheFlush` (cada 128 pipelines y no antes de `max(30 s, tamaño_MiB segundos)`).
- Magic/versión malos o I/O fallido: se borra el archivo y se crea caché vacía.
- No se lee `pipelineCacheUUID`, `vendorID` ni `deviceID` de la cabecera Vulkan ni de `VkPhysicalDeviceProperties`. Esos campos existen en el blob que devuelve el driver; Eden no los compara. El archivo no es por GPU. Log de depuración (`gpu_log_driver_debug`) imprime vendor/device/driver, no el UUID, y no invalida nada.
- `VK_KHR_driver_properties` sí se consulta (`GetDriverID`, `driverName`). Eso no es el UUID de pipeline cache.

Caché estática de shaders de host (present, blit, clears): `Device::LoadStaticPipelineCache` / `SaveStaticPipelineCache`.

- Ruta global: `shader/vulkan_static_pipelines.bin` (`StaticPipelineCacheFilename`). No por título ni por device.
- Magic `STATIC_CACHE_MAGIC_NUMBER` = `edenstpc`, `STATIC_CACHE_VERSION` = 1.
- Solo si `owns_static_pipeline_cache` (`surface != VK_NULL_HANDLE`).
- Magic/versión/tamaño corto: caché vacía, **no** borra el archivo (el save posterior hace `trunc`). Fallo de escritura: `RemoveFile`.
- Tampoco compara UUID/vendor/device.

`VK_EXT_graphics_pipeline_library` y `VK_KHR_pipeline_binary` no aparecen en `FOR_EACH_VK_EXTENSION` / `FOR_EACH_VK_FEATURE_*` ni en el renderer. No hay ruta GPL ni binarios de pipeline sueltos. `VK_EXT_memory_budget` sí se detecta (`extensions.memory_budget`) y solo activa `VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT`; no interviene en estas cachés.

## VK_ERROR_DEVICE_LOST

Implementado solo como log + aborto, sin tocar cachés.

- `Device::ReportLoss`: `LOG_CRITICAL` ("Device loss occurred!") y `sleep` 15 s. No borra `vulkan.bin`, `vulkan_pipelines.bin` ni la caché estática. No recrea device ni pipelines.
- Llamado y luego `vk::Check` / `throw` en:
  - `Scheduler::SubmitExecution` (`vkQueueSubmit`)
  - `PresentManager` (submit de la copia a la swapchain)
  - `SamplesQueryCache::Sync` (`vkGetQueryPoolResults`)
- `Swapchain::Present` y `AcquireNextImage`: `DEVICE_LOST` cae en `default`. Present loguea crítico; acquire loguea error. Ninguno llama `ReportLoss` ni invalida caché.
- `CreateGraphicsPipeline` / `CreateComputePipeline` usan `Check` sin caso propio. Pérdida durante la creación no pasa por `ReportLoss` (compute atrapa `vk::Exception` y marca el pipeline como fallido).

## Ya está / falta

| Pieza | Estado |
| --- | --- |
| Lookup invitado por dirección + hash CityHash64 + invalidación por páginas | Hecho |
| Disco de código Maxwell + clave, versión/magic, borrado si cabecera o I/O fallan | Hecho |
| Clave gráfica con `driver_id` + `driverVersion` | Hecho (lookup). El archivo no se invalida ni se filtra al cargar |
| Clave de cómputo con driver | No |
| SPIR-V / IR persistentes | No. Se regeneran. Dumps solo depuración |
| Blob `VkPipelineCache` por título, magic `yuzuvkch`, versión 19, flush periódico | Hecho |
| Invalidación explícita por `pipelineCacheUUID` / vendor / device | No. Ni en blob de juego ni en caché estática |
| Escritura atómica, cuota, poda | No |
| `DEVICE_LOST`: log en 3 sitios y excepción | Hecho. Sin recuperación ni descarte de caché. Present/acquire no llaman `ReportLoss` |
| GPL / `VK_KHR_pipeline_binary` | No referenciados |

estado: bloqueado — solo lectura de fuentes; este entorno no tiene GPU, no se creó un `VkDevice` ni se comprobó en runtime el blob, el UUID ni `VK_ERROR_DEVICE_LOST`.
