# A08 · CPU, I/O y ejecución

Implementación real de `karvex_io_readahead`, `karvex_cpu_tuning` y de la opción CMake `KARVEX_X86_64_V3`. El backend de CPU invitada sigue siendo Dynarmic en Windows x64. No se inició la línea B (AOT). No hay mediciones de esta etapa.

## Qué tenía Eden

- Lectura de archivos del anfitrión en `RealVfsFile::Read` (`src/core/file_sys/vfs/vfs_real.cpp`): `Seek` + `ReadSpan` en cada llamada. `CachedVfsDirectory` solo cachea el listado de nombres, no el contenido.
- Dynarmic A64/A32 guarda una página de código en `cached_code_page`. Toda `InvalidateCacheRange` ponía `last_code_addr = -1`, aunque el rango invalidado cayera en otra página. `IC IVAU` invalida líneas de 64 bytes y llama a ese camino.
- Ya existían `ENABLE_LTO` (OFF, `externals/cmake-modules/UseLTO.cmake`), `YUZU_BUILD_PRESET` (`generic`, `v3`, `zen2`, `zen4`, `native`) y `RemovePGO`, que solo quita `-fprofile-use` de targets no críticos. No hay opción CMake `ENABLE_PGO`.
- En Windows x64 el preset por defecto añade `-msse4.1` y `-mcx16`.

## Cambios

### `karvex_io_readahead` (defecto `false`)

| Campo | Detalle |
| --- | --- |
| Problema | Lecturas secuenciales de ROM/NCA pagan un `Seek`+lectura por llamada. |
| Evidencia | `RealVfsFile::Read` no reutiliza bytes ya leídos. |
| Implementación | Caché de ventana de 128 KiB por archivo de solo lectura (`OpenMode::Read`). Solo prefetch tras 2 lecturas secuenciales observadas. Offset y EOF se recortan al tamaño real. Mutex por archivo. Nunca escribe ni altera el archivo. Con el flag apagado corre el `Read` original. |
| Coste | Hasta 128 KiB extra por archivo abierto en solo lectura; un `Read` de disco adicional al prefetch. |
| Impacto medido | no medido |
| Riesgo | Un patrón casi secuencial puede prefetch de más; el tope de 128 KiB acota memoria. Lecturas aleatorias no prefetch. |
| Reversión | Dejar `karvex_io_readahead` en false o activar `karvex_reference_mode`. |

La lectura anticipada es síncrona en el hilo que lee: no hay hilo de fondo ni servicio permanente.

### `karvex_cpu_tuning` (defecto `false`)

| Campo | Detalle |
| --- | --- |
| Problema | Invalidar una línea de 64 bytes en otra página tiraba la página de código cacheada y forzaba un `ReadBlock` de 4 KiB en el siguiente fetch. |
| Evidencia | `ArmDynarmic64::InvalidateCacheRange` y `InstructionCacheOperationRaised` siempre asignaban `last_code_addr = -1`. Igual en A32. |
| Implementación | Con el flag, la página cacheada solo se descarta si el rango invalidado se solapa con ella. Dynarmic sigue invalidando el JIT igual. No se tocan `cpuopt_unsafe_*`, fastmem ni precisión. El valor se lee al construir el Dynarmic del núcleo. |
| Coste | Comparación de rangos en cada invalidación. |
| Impacto medido | no medido |
| Riesgo | Bajo: si hay duda de solape por desbordamiento, se trata el rango como solapado y se descarta la página. |
| Reversión | Flag en false o modo referencia. Hay que recrear el proceso invitado para releer el flag cacheado. |

No se compartió la caché JIT entre núcleos: cada núcleo sigue con su `m_jit`. Eso exigiría un diseño nuevo y no era un cambio seguro de esta pasada.

### Build `KARVEX_X86_64_V3` (CMake, defecto OFF)

| Campo | Detalle |
| --- | --- |
| Problema | El host de referencia es Zen 3 / AVX2; el binario base no usa ese ISA. |
| Evidencia | `CMakeLists.txt` ya tenía `YUZU_BUILD_PRESET=v3`, sin chequeo de CPU al arrancar. |
| Implementación | `CMakeModules/KarvexTuning.cmake`: GCC/Clang `-march=x86-64-v3 -mtune=znver3`; MSVC `/arch:AVX2`. `CheckHostCpu` aborta con mensaje claro si faltan AVX2, BMI1, BMI2, FMA, LZCNT o MOVBE. El TU del chequeo se compila sin v3. El fallback compatible es dejar la opción en OFF. En la VM se generó la build con la opción en ON: enlazó, `tests.exe` pasó y la ventana abrió en un Xeon con AVX2. No se probó en Zen 3 ni el aborto en una CPU sin AVX2. |
| Coste | El binario v3 no arranca en CPU anteriores a x86-64-v3. |
| Impacto medido | no medido |
| Riesgo | Un binario v3 en CPU vieja aborta a propósito. El chequeo usa CPUID, no instrucciones AVX. |
| Reversión | Configurar con `-DKARVEX_X86_64_V3=OFF`. |

### LTO y PGO (solo lo que existe)

- `ENABLE_LTO` (OFF): IPO de CMake. `docs/Options.md` desaconseja LTO en Windows.
- No existe `ENABLE_PGO`. PGO sería un proceso de laboratorio pasando `-fprofile-generate` y luego `-fprofile-use` al compilador; la versión final no debe recoger perfiles. `RemovePGO` solo elimina `-fprofile-use` de targets marcados.
- `YUZU_BUILD_PRESET` sigue disponible (`v3`, `zen2`, `zen4`, `native`). `KARVEX_X86_64_V3` es el interruptor KARVEX, apagado por defecto.

## Flags

| Flag | Defecto | Efecto si false/0 |
| --- | --- | --- |
| `karvex_io_readahead` | false | `RealVfsFile::Read` original |
| `karvex_cpu_tuning` | false | invalidación original, siempre tira la página cacheada |
| `karvex_reference_mode` | false | `KarvexValue` fuerza false |
| `KARVEX_X86_64_V3` | OFF | build x86-64 de siempre |

## No hecho a propósito

- Caché JIT compartida entre núcleos, AOT, intérprete nuevo.
- Hilo asíncrono de prefetch y copia masiva a SSD: el prompt pide no duplicar contenedores; la ventana de 128 KiB cubre lecturas repetidas sin clonar el juego.
- Cambiar prioridades, energía o servicios del sistema.
- Frames in flight: se trata en `A07-imagen.md`.

## Pruebas pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| Flag I/O apagado | Misma secuencia de lecturas y mismo contenido que Eden |
| Lectura secuencial de un NCA grande | Bytes idénticos; EOF y offset final correctos |
| Lectura aleatoria | Sin prefetch; contenido idéntico |
| Archivo de solo lectura | Tamaño y mtime del archivo anfitrión intactos |
| `karvex_cpu_tuning` on/off | Misma salida de un homebrew que hace `IC IVAU` |
| CPU sin AVX2 con build v3 | Aborto con el mensaje KARVEX, sin instrucción ilegal previa |
| CPU Zen 3 con build v3 | Arranque normal |
| Build con opción OFF | Arranca en CPU x86-64 sin v3 |

estado: código implementado, pendiente de validar
