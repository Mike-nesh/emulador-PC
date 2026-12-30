# A03 · Texturas

Auditoría de código. No hay GPU, driver ni juego en esta pasada. Cero cambios de semántica. Los números de PR del prompt no están en el fuente; abajo se dice qué mecanismo sí está en el árbol.

## Ajustes reales

`src/common/settings/settings_enums.ixx`:

- `AstcDecodeMode`: `Cpu`, `Gpu`, `CpuAsynchronous`. Ajuste `accelerate_astc`. Defecto: `AstcDecodeMode::Gpu` (`settings.ixx`).
- `AstcRecompression`: `Uncompressed`, `Bc1`, `Bc3`. No hay `Bc7`. Ajuste `astc_recompression`. Defecto: `AstcRecompression::Uncompressed`.
- `AnisotropyMode`: `Automatic`, `Default`, `X2`, `X4`, `X8`, `X16`. Ajuste `max_anisotropy`. Escritorio: `Automatic`. Android: `Default`.
- `GpuUnswizzleSize` (`VerySmall`…`VeryLarge`), `GpuUnswizzle` (`VeryLow`…`High`), `GpuUnswizzleChunk` (`VeryLow`…`High`). `gpu_unswizzle_enabled` nace en `false` (`Category::RendererHacks`).

El texto de la UI está en `src/qt_common/config/shared_translation.cpp`. BC1 se etiqueta “Low quality”, BC3 “Medium quality”, sin recompresión “Best quality”. No es una medición.

## ASTC

Si el host no puede muestrear ASTC, la textura se convierte. Vulkan lo decide en `Device::ComputeIsOptimalAstcSupported` (`vulkan_device.cpp`): hace falta `textureCompressionASTC_LDR` y los 14 tamaños UNORM+sRGB con sampled, filtro lineal y transfer. Si eso pasa, el formato invitado se queda; `VK_EXT_astc_decode_mode` solo fija la vista LDR a `VK_FORMAT_R8G8B8A8_UNORM` (`vk_texture_cache.cpp`). No es el ajuste `AstcDecodeMode`.

Sin ASTC nativo (`Image::Image` en `vk_texture_cache.cpp`, espejo GL en `gl_texture_cache.cpp`):

| Ajuste | Qué hace el código |
| --- | --- |
| `Gpu` y `Uncompressed` y `depth == 1` | `ImageFlagBits::AcceleratedUpload`. Compute `astc_decoder.comp` (`AstcDecoderPass` / `UtilShaders::ASTCDecode`). Salida de storage: `VK_FORMAT_A8B8G8R8_UNORM_PACK32` o `rgba8`. |
| `Gpu` con `Bc1`/`Bc3`, o ASTC con `depth != 1` | No entra el compute. Cae a CPU. |
| `Cpu` | Síncrono. `ImageFlagBits::Converted`. |
| `CpuAsynchronous` | `ImageFlagBits::AsynchronousDecode`. Un hilo `TextureDecoder`. |

CPU: `Tegra::Texture::ASTC::Decompress` en `src/video_core/textures/astc.cpp` (FasTC). Hilos por fila (`GetThreadWorkers`, `workers.cpp`). No hay ruta AVX2 ni F16C en ese archivo. Los extremos HDR se bajan a byte (`HalfToClampedByte`). No es HDR fiel.

Recompresión, solo si el ajuste no es `Uncompressed`: se descomprime a RGBA8 y luego `Tegra::Texture::BCN::CompressBC1` o `CompressBC3` (`bcn.cpp`, `stb_dxt`). BC1 usa umbral de alfa 128. Tamaños en `VideoCore::Surface::TranscodedAstcSize` (`surface.cpp`): BC1 = RGBA8/8, BC3 = RGBA8/4. sRGB de host: `VK_FORMAT_BC1_RGBA_SRGB_BLOCK` / `BC3_SRGB_BLOCK` o los DXT1/DXT5 de GL (`maxwell_to_vk.cpp`, `SelectAstcFormat`). Es con pérdida. No mira si el bloque es color, máscara o normal. `PixelFormat::BC7_*` existe como formato invitado; si el host no tiene `textureCompressionBC` se descomprime, no se usa como destino de ASTC.

## Unswizzle

Camino normal, CPU: `UnswizzleImage` → `Tegra::Texture::UnswizzleTexture` (`texture_cache/util.cpp`, `textures/decoders.cpp`). Pitch lineal solo copia. Block-linear recorre niveles y capas. `ConvertImage` va después, solo si `ImageFlagBits::Converted`.

Unswizzle GPU (`#3246` en espíritu, apagado): `RefreshContents` en `texture_cache.h` lo pide solo si el flag está on, el formato es BCn (`IsPixelFormatBCn`), la imagen es `e3D`, un nivel, una capa, no está `GpuModified`, y `MapSizeBytes >= gpu_unswizzle_maxsize`. Ese umbral es un suelo, no un techo: `Large` = 256 MiB, `VeryLarge` = 512 MiB. El nombre de la UI (“Max”) no coincide con el `>=`.

Vulkan arma `BlockLinearUnswizzle3DPass` (`block_linear_unswizzle_3d_bcn.comp`) solo con el flag. Trocea por `GpuUnswizzle` (4–64 MiB) y `GpuUnswizzleChunk` (32–512 slices) y espera 4 frames entre texturas. OpenGL ignora `z_start`/`z_count` y llama `BlockLinearUpload3D`. Hay otro pase 2D de color no comprimido (`BlockLinearUnswizzle2DBufferPass`); no es el interruptor de BCn 3D.

## Caché

`TextureCache` (`texture_cache.h`): página CPU/GPU, alias, vistas, solapes. `WriteMemory` marca **toda** la imagen `CpuModified`. `RefreshContents` re-sube la imagen entera. No hay actualización por bloque ASTC (`#4909` no está en este árbol).

`RunGarbageCollector` usa la memoria de dispositivo si el runtime la reporta; si no, `DEFAULT_EXPECTED_MEMORY` (1 GiB + 125 MiB) más un colchón. `CostlyLoad` (ASTC/BCn convertidos) no se tira salvo modo agresivo. Una imagen `IsDecoding` no se recoge.

Vida del async (`#4807`): `AsyncDecodeContext::cancelled`. `DeleteImage` lo pone y saca la textura de `unswizzle_queue` antes de reutilizar el id. `TickAsyncDecode` no sube si fue cancelada. `#4834` no deja rastro en esta revisión; no se da por integrado.

Profundidad/esténcil no pasa por ASTC. Las copias raras de depth las trata `ShouldReinterpret` / `DeduceBlitImages`. No se generan mips de más: se respetan `info.resources.levels`.

Anisotropía: `Tegra::Texture::TSCEntry::MaxAnisotropy` (`textures/texture.cpp`). `Default` deja el valor del invitado. `X2`…`X16` suman al exponente. `Automatic` solo suma si la escala de resolución es > 1. `depth_compare` o filtro no bilineal sin anisotropía invitada se queda en 1. El enum `Tegra::Texture::Anisotropy` es otra cosa (estado del sampler).

## No cambiar sin medición en GPU

- No crear ruta UMA ni zero-copy. El staging (`vk_staging_buffer_pool.cpp`) ya mira heaps device-local host-visible para el buffer de stream. Eso no es una arquitectura UMA.
- No forzar `AstcRecompression::Bc1` ni `Bc3`. El defecto sigue en `Uncompressed`. BC1/BC3 no son sin pérdida y no distinguen normales ni máscaras.
- No forzar `AnisotropyMode` (ni `X16` ni apagar `Automatic`). El texto “safe at 16x” de la UI no es un resultado de la Vega 8.
- No encender `gpu_unswizzle_enabled` ni mover sus umbrales. El pase es estrecho (BCn 3D) y en OpenGL el troceo por slices no se usa.
- No cambiar el defecto `AstcDecodeMode::Gpu` ni sustituir el decoder por astcenc. No hay cifra de tiempo, VRAM ni imagen.

Estado: **bloqueado**.
