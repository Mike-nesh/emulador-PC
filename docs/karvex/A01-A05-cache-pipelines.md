# A01 y A05 — Cachés y pipelines

Revisión de código y implementación. Esta máquina no creó un `VkDevice` ni midió FPS. Impacto medido: no medido.

Las pruebas de `src/tests/karvex/cache_policy.cpp` (etiqueta `[cache]`) pasan dentro de la suite completa. Cubren tope de tamaño, cabecera, ruta temporal, reemplazo de archivo, tope de workers e identidad de driver.

## Qué ya tenía Eden

Cuatro almacenes distintos:

1. Caché invitada en RAM (`ShaderCache`): dirección + hash CityHash del código Maxwell. Invalidación por página de 16 KiB.
2. Disco invitado `shader/{title_id}/vulkan.bin`: magic `yuzucach` + versión 19. Código Maxwell y clave. No guarda SPIR-V.
3. SPIR-V efímero: `EmitSPIRV` → `vkCreateShaderModule`.
4. Blob del driver `vulkan_pipelines.bin` y caché estática global `vulkan_static_pipelines.bin`.

`FixedPipelineState::Refresh` copia `driver_id` y `driver_version`. Esos campos entran en `Size()`, y `Size()` llega hasta `offsetof(xfb_state)`, así que un cambio de driver o de versión hace que la clave de runtime no coincida con la guardada.

Workers: `hardware_concurrency - 1`, o 1 si `HasBrokenParallelShaderCompiling`. `use_asynchronous_shaders` sigue en false por defecto. Con async, `BuiltPipeline` puede devolver null y el rasterizador omite el draw, salvo los casos que #4639 obliga a esperar.

## PRs pedidos

| PR | En este árbol |
| --- | --- |
| #4174 `[vk] invalidate shader cache automatically if !=driverId or !=driverVersion` | Sí. Commit `1643d8766f`, ancestro de HEAD. Mete `driver_id`/`driver_version` en la clave. No se reimplementó. |
| #4639 EDS3 depth clamp y async shader | Sí. Commit `6a767ac43a`, ancestro de HEAD. Los draws con efectos laterales, transform feedback, rasterizer off o RT menor de 640×360 esperan la pipeline. |
| #4664 | No está el commit `fef09f8f7f`. El PR se cerró el 19 de noviembre de 2026. El arreglo de draws con efectos laterales entró por #4639. |

## Revisión del parche A01 anterior

`git diff master` sobre los archivos propios y sobre `vk_swapchain.cpp`.

Defectos reales del parche anterior, corregidos en esta pasada:

- El comportamiento nuevo corría siempre. Ahora queda detrás de `karvex_safe_cache`. Con la opción en false, o con `karvex_reference_mode`, vuelve la ruta de master.
- `Device::ReportLoss` recorría todo `ShaderDir` y borraba el `vulkan_pipelines.bin` de todos los juegos. El destructor y el flush podían volver a escribir el blob después. El iterador recursivo podía lanzar al avanzar. Ahora solo se borra el archivo del título activo y la caché estática, y un flag impide reescribirlos.
- `filename.string() + ".tmp"` en Windows usa la página ANSI y puede fallar o deformar rutas no ASCII. El temporal se forma con `path += ".tmp"`.
- `FileEnvironment::Deserialize` hacía `code.resize` y bucles con longitudes `u64` sin tope. Un campo corrupto podía pedir una asignación enorme o `bad_alloc`, que `LoadPipelines` no capturaba.
- La cabecera del blob se rechazaba si `header_version != 1` o el tamaño no encajaba, y se borraba el archivo. MoltenVK y AMD (RADV y el driver propietario) escriben `VkPipelineCacheHeaderVersionOne` de 32 bytes, little-endian. El UUID de MoltenVK cambia con cada build de MoltenVK; eso es invalidación correcta, no una cabecera rara. Aun así, una cabecera no reconocida ya no se borra: se deja que `vkCreatePipelineCache` decida. Un vendor, device o UUID distinto sí se descarta.
- Tope de 512 MiB también en el blob del driver y en la caché estática, para no reservar el tamaño de un archivo corrupto.

El `throw` de `vk_swapchain.cpp` en `VK_ERROR_DEVICE_LOST` lo captura ahora `PresentThread`. El detalle está en `A07-imagen.md`.

## Cambios

### karvex_safe_cache (default true)

| Campo | Contenido |
| --- | --- |
| Problema | Caché truncada, blob de otro dispositivo, escritura a medias, pérdida de dispositivo que borra cachés ajenas o las reescribe. |
| Evidencia | `SerializePipeline` append sin tope en master. `LoadPipelines` borraba el archivo entero ante `ios::failure`. `LoadVulkanPipelineCache` no miraba UUID. `ReportLoss` de master solo registraba y dormía. |
| Implementación | Validación de longitudes y de `num_envs` (1..6). Recorte al último registro bueno. Tope 512 MiB en disco invitado y en blobs del driver. Escritura a `.tmp` y rename. Cabecera Vulkan: coincidencia estricta solo si es versión 1 de 32 bytes; si no se reconoce, se prueba el driver. `ReportLoss` borra solo el `vulkan_pipelines.bin` del título activo y la caché estática, y bloquea escrituras posteriores. |
| Coste | Una pasada extra de lectura al cargar. Un rename por volcado. |
| Impacto medido | no medido |
| Riesgo | Un driver con cabecera distinta de la versión 1 sigue dependiendo de que `vkCreatePipelineCache` acepte o ignore el blob. En Windows el rename no es atómico si el destino existe: se borra el destino y se reintenta. |
| Reversión | `karvex_safe_cache=false` o `karvex_reference_mode=true`. |

### karvex_pipeline_warmup (default false)

Verificado en código: `LoadDiskResources` mete la pipeline bajo la clave leída del disco. En runtime `Refresh` escribe el `driver_id` y `driver_version` actuales. `Hash` y `operator==` usan `Size()`, que incluye esos dos campos. Una entrada de otro driver se recompila y no se vuelve a encontrar. Tampoco se borra del archivo.

| Campo | Contenido |
| --- | --- |
| Problema | Tras cambiar de driver, el warmup reconstruye pipelines que el juego no usa, y deja duplicados y claves incompatibles en disco. |
| Evidencia | `vk_pipeline_cache.cpp` `LoadDiskResources` y `fixed_pipeline_state.cpp` `Refresh`. |
| Implementación | Antes de cargar, `CompactVulkanGuestCache` reescribe `driver_id`/`driver_version`, descarta claves cuyo estado dinámico, provoking vertex o XFB no coinciden con el dispositivo, y deduplica. Conserva el orden del archivo (orden de descubrimiento). Al encolar, se vuelve a reescribir y deduplicar por si el compactado no pudo escribir. No se omite ningún draw: el warmup solo alimenta `graphics_cache`/`compute_cache`. |
| Coste | Una lectura y, si hubo cambios, una reescritura de `vulkan.bin` al arrancar el título. |
| Impacto medido | no medido |
| Riesgo | Compactar exige deserializar el archivo. Si el archivo está corrupto, el compactado se abandona y la carga sigue. Reescribir la identidad del driver asume que el SPIR-V se genera otra vez con el perfil actual; el disco no guarda SPIR-V, así que eso ya era cierto. |
| Reversión | `karvex_pipeline_warmup=false`. |

### karvex_pipeline_workers (default 0)

| Campo | Contenido |
| --- | --- |
| Problema | En un equipo de 16 hilos el constructor abre 15 workers de pipeline, que compiten con el hilo de GPU y el de presentación. |
| Evidencia | `GetTotalPipelineWorkers` en `vk_pipeline_cache.cpp`. |
| Implementación | Si el valor es 1..16, el número de workers es el mínimo entre el original y ese tope, nunca menos de 1. 0 deja el cálculo original, incluido el tope de Android. `HasBrokenParallelShaderCompiling` sigue forzando 1. |
| Coste | Menos paralelismo de compilación si el tope es bajo. |
| Impacto medido | no medido |
| Riesgo | Un tope de 1 alarga la carga de caché. No cambia el resultado de ningún draw. |
| Reversión | `karvex_pipeline_workers=0`. |

## GPL y binarios de pipeline

`VK_EXT_graphics_pipeline_library` y `VK_KHR_pipeline_binary` no están en `FOR_EACH_VK_EXTENSION` ni se habilitan al crear el device. El log de caps solo anota si el físico las anuncia. No hay medida de tiempo de creación ni informe de extensiones de la Vega 8 de referencia. Una ruta GPL exige compilar bibliotecas parciales, enlazar, y tratar `VK_PIPELINE_COMPILE_REQUIRED` compilando por la ruta normal y esperando: nunca omitiendo el draw. Sin esa validación no se abre un camino especulativo. Decisión: no implementar GPL ni `VK_KHR_pipeline_binary` en esta pasada.

## Flags

| Opción | Default | Efecto si está activa | Si está inactiva o hay modo referencia |
| --- | --- | --- | --- |
| `karvex_safe_cache` | true | Endurece carga, escritura, UUID y pérdida de dispositivo | Ruta de master |
| `karvex_pipeline_warmup` | false | Reescribe driver, deduplica y compacta `vulkan.bin` antes del warmup | Carga original; claves de otro driver no aciertan |
| `karvex_pipeline_workers` | 0 | Tope 1..16 de workers de pipeline | `hardware_concurrency - 1` |

## Qué no se implementó

- Ruta GPL y binarios de pipeline: ver arriba.
- Caché de SPIR-V en disco: Eden no la tiene; el perfil de emisión depende del driver y guardarla exigiría invalidarla con el mismo criterio.
- Poda de la caché invitada en RAM cuando un shader se invalida: la entrada vieja sigue en el mapa bajo el hash anterior. No se cambió; no forma parte del warmup en disco.
- No se omite ningún draw, ni en warmup ni en pérdida de dispositivo.

## Pruebas pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| `karvex_safe_cache=false` | `vulkan.bin`, `vulkan_pipelines.bin` y la caché estática se comportan como master: append, borrado entero ante error de lectura, sin comprobar UUID. |
| Archivo `vulkan.bin` cortado a mitad de registro, safe cache on | Se conservan los registros completos. No se borra el archivo entero. El juego arranca. |
| `code_size` o contadores enormes en un registro | No hay `bad_alloc` ni cuelgue. Se recorta o se descarta ese tramo. |
| Blob del driver de otra GPU o de otro UUID | No se pasa a `vkCreatePipelineCache` como caché válida. Se crea una caché vacía. El archivo ajeno se borra. |
| Cabecera que no es versión 1 | No se borra solo por eso. Si el driver la rechaza, se sigue con caché vacía. |
| Ruta de usuario con caracteres no ASCII | Se crea y se reemplaza `vulkan_pipelines.bin`. No queda un `.tmp` huérfano con nombre deformado. |
| `VK_ERROR_DEVICE_LOST` con dos títulos en `shader/` | Solo desaparece el `vulkan_pipelines.bin` del título activo y `vulkan_static_pipelines.bin`. El otro título, `vulkan.bin`, partidas y config siguen. Un flush o el destructor no recrean el blob borrado. |
| Presentación asíncrona y device lost | El hilo `VulkanPresent` captura la excepción y el proceso no termina por ese hilo. |
| Cambio de driver con warmup off | Las pipelines del disco se reconstruyen y el primer uso en juego vuelve a compilar. |
| Cambio de driver con warmup on | Tras la carga, un draw cuya clave solo difería en `driver_id`/`driver_version` encuentra la pipeline ya construida. `vulkan.bin` queda sin esas claves viejas ni duplicados. |
| Entrada con dynamic state distinto del device, warmup on | No se reconstruye en el warmup. El draw posterior compila por la ruta normal. Ningún draw se omite por el compactado. |
| `karvex_pipeline_workers=2` en una CPU de más de 3 hilos | El proceso tiene 2 hilos `VkPipelineBuilder`. Con 0, el número vuelve al original. |
| MoltenVK o AMD, safe cache on, mismo driver | La segunda ejecución reutiliza `vulkan_pipelines.bin`. Tras actualizar MoltenVK, el UUID cambia y la caché del driver se regenera. |

estado: código implementado, pendiente de validar.
