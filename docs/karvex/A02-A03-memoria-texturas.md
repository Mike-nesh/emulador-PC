# A02–A03 · Memoria, readback y texturas

Implementación cableada. Sin GPU, driver ni juego en esta pasada. Impacto medido: **no medido**. Los números de PR se contrastaron con `git log` de este árbol.

Sustituye `docs/karvex/A03-texturas.md`. Los hechos de auditoría que siguen vigentes se conservan.

## PRs del prompt en este árbol

| PR | Qué dice el prompt | Qué hay en `git log` |
| --- | --- | --- |
| #3246 | Unswizzle GPU y streaming, enero 2026 | Presente: `ecd01e13fd` *Implement GPU-accelerated texture unswizzling… (#3246)*. Luego `5acddfde16` revierte parte por rendimiento (#3456). El interruptor `gpu_unswizzle_enabled` sigue apagado por defecto. |
| #4909 | Actualización parcial ASTC | **No está.** `git log --grep='(#4909)'` no devuelve commits Eden. El merge `88898861a6` es un PR viejo de yuzu (`lioncash/interrupt`), no este cambio. |
| #4834 | Cambios experimentales | **No está.** El merge `5760a283f6` es yuzu `lioncash/copy-fn`. |
| #4807 | Decode ASTC async sobre imagen ya borrada | Presente: `0ffa9605f4` *[texture_cache] async ASTC-decode writes to an image already removed (#4807)*. |
| #4996 | Pérdida de escrituras por readback | **No está** con ese número Eden. El merge `c1f4f013fe` es yuzu `bunnei/use-4jits`. El buffer cache sí recorta rangos GPU-modified; las texturas siguen bajando la imagen entera. |
| #4907 | Readbacks perezosos | **No está** con ese número Eden. El merge `7e733589be` es yuzu `nvdrv-cleanup`. Sí existe `HasLazyReadback` / páginas lazy en el buffer cache, por otros commits. |
| #4182 | Sync y timing del buffer cache | Presente: `a27d35463e` *Improve synchronization and refactor buffer cache timing logic (#4182)*. |

## Lo que Eden ya tenía

### Memoria

`TextureCache` y `BufferCache` calculan umbrales de GC en el constructor a partir de `GetDeviceLocalMemory()`. Si `CanReportMemoryUsage()` (`VK_EXT_memory_budget`), `TickFrame` sustituye la estimación por `GetDeviceMemoryUsage()`. Sin la extensión, el uso es la suma alineada de imágenes/buffers.

`Device::CollectPhysicalMemoryInfo` ya lee `heapBudget` cuando existe la extensión y recorta `device_access_memory`. En iGPU aplica un tope 4/6 GiB ligado a `vram_usage_mode`. Eso no es una ruta UMA de zero-copy.

VMA se crea con `VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT` si la extensión está. El staging pool reutiliza buffers por nivel log2 y borra hasta 16 entradas libres por tick y caché. El buffer de stream mira heaps device-local host-visible; no mapea recursos al azar.

### Readback

Texturas: `DownloadMemory` baja **cada** imagen descargable de la región, borra `GpuModified` y hace `Finish()` por imagen. No mira si la imagen estaba sucia. `GetFlushArea` expande al rectángulo completo de las imágenes `GpuModified`. Las copias son `FullDownloadCopies`. El camino async (`PopAsyncFlushes`) ya agrupa en un staging y espera una vez.

Buffers: `DownloadBufferMemory` solo copia rangos `ForEachDownloadRangeAndClear` ∩ `gpu_modified_ranges`. Un `Finish()` por buffer.

### Texturas (auditoría conservada)

`AstcDecodeMode`: `Cpu`, `Gpu`, `CpuAsynchronous`. Defecto `Gpu`. `AstcRecompression`: `Uncompressed`, `Bc1`, `Bc3`. Defecto `Uncompressed`. No hay BC7 como destino ASTC.

Sin ASTC nativo: decode GPU solo si `Uncompressed` y `depth == 1`. Si no, CPU (`Tegra::Texture::ASTC::Decompress`). Recompresión: RGBA8 y `CompressBC1`/`CompressBC3`. Con pérdida. No mira máscara, normal ni dato lineal.

`WriteMemory` marca la imagen entera `CpuModified`. `RefreshContents` resube la imagen entera. No hay parche por bloque ASTC.

GC: `CostlyLoad` no se tira salvo modo agresivo. `IsDecoding` no se recoge.

Anisotropía: `TSCEntry::MaxAnisotropy`. El sampler Vulkan copia `tsc.LodBias()` a `mipLodBias` sin sesgo extra.

Unswizzle GPU: solo BCn 3D, un nivel, una capa, tamaño ≥ umbral, flag apagado.

## Cambios

### `karvex_memory_budget` (defecto `false`)

| Campo | Contenido |
| --- | --- |
| Problema | Los umbrales de GC se fijan al crear la caché. El staging borra 16 entradas aunque la VRAM esté justa. Sin `VK_EXT_memory_budget` no hay uso de heap en vivo. |
| Evidencia | `texture_cache.h` constructor / `TickFrame`; `buffer_cache.h` igual; `vk_staging_buffer_pool.cpp` `deletions_per_tick = 16`; `Device::CanReportMemoryUsage`. |
| Implementación | `Karvex::ComputeMemoryThresholds`: headroom `max(budget/10, 128 MiB)`, histéresis `max(budget/20, 64 MiB)`. `Device::GetMemoryBudgetAndUsage` suma `vmaGetHeapBudgets` en los heaps válidos (VMA rellena budget=tamaño de heap y usage=bytes asignados si falta la extensión). Texture/buffer cache refrescan umbrales cada frame. Staging pasa a 64 borrados/tick bajo presión. Misma política en iGPU y dGPU. |
| Coste | Una consulta VMA por frame en cada caché y en el staging, solo con el flag. |
| Impacto medido | no medido |
| Riesgo | Umbrales distintos a Eden; un budget 0 deja los umbrales originales. Histéresis mal calibrada puede recortar de más o de menos. |
| Reversión | Flag a `false` o `karvex_reference_mode`. |

### `karvex_precise_readback` (defecto `false`)

| Campo | Contenido |
| --- | --- |
| Problema | Un flush de texturas espera a la GPU una vez por imagen y puede bajar imágenes que no están `GpuModified`. |
| Evidencia | `TextureCache::DownloadMemory`: `Finish()` dentro del bucle; no hay filtro `GpuModified`. `DmaImageId` sí omite imágenes no modificadas. |
| Implementación | Con el flag: se omiten imágenes descargables sin `GpuModified`; las sucias se copian a un solo staging, un `Finish()`, y el swizzle a memoria invitada en el mismo orden de `modification_tick`. El orden de escrituras más nuevas se conserva. No se tocan barreras del buffer cache (ya son por rango). No se recorta el interior de una imagen: el swizzle block-linear sigue necesitando la imagen completa. |
| Coste | Un staging más grande en flushes con varias imágenes. Menos esperas. |
| Impacto medido | no medido |
| Riesgo | Si `GpuModified` mintiera, se dejaría de bajar una imagen. El flag original ya usa ese bit para `MustFlushRegion`. |
| Reversión | Flag a `false`. |

No había un wait redundante demostrable en el readback de buffers sin reescribir fences. El arreglo seguro está en texturas.

### `karvex_cost_aware_textures` (defecto `false`)

| Campo | Contenido |
| --- | --- |
| Problema | El GC LRU trata igual un blit barato y un ASTC/BCn convertido, salvo `CostlyLoad` fuera de modo agresivo. Las texturas grandes no convertidas pueden irse y volver (thrashing). |
| Evidencia | `RunGarbageCollector`; `ImageFlagBits::CostlyLoad` en decode ASTC/BCn. |
| Implementación | `ShouldSkipTextureEviction`: se conservan las reglas originales y, además, texturas caras (`CostlyLoad`, `Converted`, o ≥ 4 MiB) no se echan hasta modo agresivo (`critical`). En agresivo sí se liberan. `IsDecoding` sigue intocable. |
| Coste | Unos flags por candidato LRU. |
| Impacto medido | no medido |
| Riesgo | Bajo presión media la VRAM baja más despacio. El modo crítico sigue recortando. |
| Reversión | Flag a `false`. |

### `karvex_safe_recompression` (defecto `false`)

| Campo | Contenido |
| --- | --- |
| Problema | Si el usuario elige BC1/BC3, **todo** ASTC no nativo se recomprime. BC no es lossless. |
| Evidencia | `ConvertImage`, `CalculateConvertedSizeBytes`, `MaxwellToVK::SurfaceFormat`. |
| Implementación | Se conserva RGBA8 exacto si: no es 2D, `depth != 1`, ancho o alto &lt; 16, o el formato **no** es sRGB. Solo se recomprime ASTC sRGB 2D de al menos 16×16. Tamaño convertido, upload, imágenes y vistas de Vulkan y OpenGL usan la misma función, `VideoCommon::KarvexKeepExactAstc`. |
| Qué se puede identificar | Tipo, tamaño, profundidad, sRGB vs UNORM. **No** se puede saber por el formato si un UNORM es color, máscara, normal o dato numérico. Por eso todo UNORM se queda exacto. No hay pase extra por canal tras el decode: el formato host ya está fijado al crear la imagen. Profundidad/esténcil no pasa por ASTC. |
| Coste | Las texturas exactas ocupan más VRAM que BC. |
| Impacto medido | no medido |
| Riesgo | La decisión se recalcula en cada uso. La opción no es modificable en caliente, pero cambiarla con un juego abierto desalinearía formato y datos. |
| Reversión | Flag a `false`. El defecto de `astc_recompression` sigue `Uncompressed`. |

### `karvex_lod_bias` (defecto `0`, rango −100…100 centésimas)

| Campo | Contenido |
| --- | --- |
| Problema | No había sesgo LOD extra opt-in. |
| Evidencia | `Sampler::Sampler`: `.mipLodBias = tsc.LodBias()`. |
| Implementación | Se suma `valor/100` solo si hay mipmaps (`mipmap_filter != None`) y algún filtro lineal (min, mag o mip). Se recorta a `±maxSamplerLodBias`. 0 deja el bias invitado. Los samplers se cachean por TSC; el valor se lee al crear el sampler. |
| Coste | Una suma y un clamp al crear el sampler. |
| Impacto medido | no medido |
| Riesgo | Bias positivo acerca mips (más blur); negativo aleja (más shimmering). |
| Reversión | Poner 0. |

## Vida del decode ASTC async

Tras #4807:

- `DeleteImage` marca `cancelled` en **todos** los `async_decodes` con ese `image_id` y saca la imagen de `unswizzle_queue` (libera staging diferido).
- `TickAsyncDecode` no sube si `cancelled`. El worker escribe en `AsyncDecodeContext`, no en la `Image`.
- GC ignora `IsDecoding`.
- El worker de unswizzle GPU no usa decode ASTC.

Residual: `cancelled` es `bool` no atómico; `DeleteImage` y `TickAsyncDecode` corren en el hilo de GPU. El worker no lee `cancelled`. No se ha ejecutado un cierre a mitad de decode en esta pasada.

`TickAsyncUnswizzle` asume que el `image_id` de la cola sigue vivo; `DeleteImage` lo retira antes de reciclar el slot.

## Flags

| Opción | Defecto | Con `karvex_reference_mode` |
| --- | --- | --- |
| `karvex_memory_budget` | false | off |
| `karvex_precise_readback` | false | off |
| `karvex_cost_aware_textures` | false | off |
| `karvex_safe_recompression` | false | off |
| `karvex_lod_bias` | 0 | 0 |

Lectura: `Settings::KarvexValue(...)`. En false/0 corre el camino original.

## No hecho a propósito

- Ruta UMA / zero-copy.
- Encender `gpu_unswizzle_enabled` o forzar BC1/BC3/anisotropía.
- Actualización parcial ASTC (#4909 no está; `WriteMemory` sigue invalidando la imagen entera).
- Decode ASTC parcial o AVX2 nuevo.
- Recorte intra-imagen del readback (el swizzle block-linear no lo permite con seguridad aquí).
- Quitar fences del buffer cache.
- BC7 como destino de recompresión.

## Pruebas sintéticas hechas

Catch2, prefijo `mem_`: `src/tests/karvex/mem_budget.cpp`, `mem_texture.cpp`. 10 casos, 41 aserciones, PASS en esta máquina (política pura, sin Vulkan).

## Etapa II (caso \| criterio)

| Caso | Criterio |
| --- | --- |
| Flags en defecto / reference mode | Mismos umbrales de GC, un `Finish` por imagen, recompresión global, `mipLodBias` = invitado. |
| `karvex_memory_budget` con y sin `VK_EXT_memory_budget` | GC arranca cerca de budget−headroom; no oscila cada frame; staging libera más bajo presión; no hay OOM nuevo. |
| Flush de varias texturas sucias, `precise_readback` | Un wait; memoria invitada igual que el camino original; imagen limpia en la región no se pisa. |
| Read-after-write y write-after-read de RT | El juego ve los mismos bytes que en referencia. |
| Presión de VRAM, `cost_aware_textures` | ASTC/grandes sobreviven el primer recorte; en crítico sí bajan; no hay leak ni imagen negra por textura desaparecida. |
| ASTC sRGB 256², recompresión BC3, `safe_recompression` | Sigue BC. ASTC UNORM, 8×8 o 3D: RGBA8, sin bloques BC. |
| Sampler con mips + filtro, `lod_bias=25` | Bias invitado + 0.25, dentro del límite del device. Nearest sin filtro de mip: sin cambio. |
| Cierre a mitad de decode ASTC async | Sin escritura a imagen reciclada ni crash. |
| OpenGL + `safe_recompression` | Mismo resultado que en Vulkan para ASTC UNORM, 8×8 o 3D. |

Estado: **código implementado, pendiente de validar**.
