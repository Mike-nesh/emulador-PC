# A08 · Ruta de CPU

Auditoría de solo lectura. No se cambió código, no se apagó ninguna comprobación y no se abrió la línea B (AOT).

## Backend

`ENUM(CpuBackend, Dynarmic, Nce)` en `src/common/settings/settings_enums.ixx`. No hay intérprete ni AOT en el enum.

`cpu_backend` (`src/common/settings/settings.ixx`) usa el constructor con rango: valor por defecto, mínimo, máximo.

- Con `HAS_NCE`: defecto `Nce`, mínimo `Dynarmic`, máximo `Nce`.
- Sin `HAS_NCE`: defecto, mínimo y máximo son `Dynarmic`.

`HAS_NCE` solo se define si `ARCHITECTURE_arm64` y (Android o Linux): `CMakeLists.txt`. En Windows x64 (5700G) no existe. El proceso elige interfaz en `KProcess::InitializeInterfaces` (`src/core/hle/kernel/k_process.cpp`): `ArmNce` solo si `HAS_NCE`, el proceso es aplicación y `Settings::IsNceEnabled()`; si no, `ArmDynarmic64` o `ArmDynarmic32`.

NCE (`src/core/arm/nce/arm_nce.cpp`) ejecuta código invitado en un host ARM. `SetNceEnabled` (`src/common/settings/settings.cpp`) exige fastmem y espacio de 39 bits; si falta, cae a Dynarmic. No aplica a este host x86-64.

## Dynarmic

Árbol vendido `src/dynarmic` (proyecto 7.0.0). Cada uno de los 4 núcleos (`NUM_CPU_CORES` en `src/core/hardware_properties.h`) tiene su propio `m_jit`. Caché de código: 512 MiB en x86-64, 128 MiB en ARM64 y algunos BSD (`arm_dynarmic_64.cpp` / `arm_dynarmic_32.cpp`). No hay caché de bloques compartida entre núcleos. Al compilar en multihilo, `CompileBegin` pide stall a los otros núcleos; no reutiliza su traducción.

Invalidación: `InvalidateCacheRange` por JIT, más una página de código en el callback (`cached_code_page`), no un almacén común. El monitor exclusivo es uno por proceso y se pasa como `global_monitor`.

`cpu_accuracy` por defecto es `Auto`. En A64 Auto se fuerza `unsafe_optimizations`, `Unsafe_UnfuseFMA`, `fastmem_address_space_bits = 64` y `Unsafe_IgnoreGlobalMonitor`, sin leer los flags de abajo. En A32 Auto se fuerza unfuse FMA, ignorar FPCR estándar, NaN inexacto e ignorar el monitor global. `Paranoid` apaga optimizaciones. `Accurate` deja el config base. Esto no se modificó.

## `cpuopt_unsafe_*`

Declarados en `src/common/settings/settings.ixx`, categoría `CpuUnsafe`. Solo los consulta el caso `CpuAccuracy::Unsafe`. Textos en `src/qt_common/config/shared_translation.cpp`.

| Ajuste | Defecto | A64 Unsafe | A32 Unsafe |
| --- | --- | --- | --- |
| `cpuopt_unsafe_host_mmu` | `true` en Apple, Linux, Android y Win32; `false` en el resto | si está off, quita fastmem | igual |
| `cpuopt_unsafe_unfuse_fma` | `true` | `Unsafe_UnfuseFMA` | igual |
| `cpuopt_unsafe_reduce_fp_error` | `true` | `Unsafe_ReducedErrorFP` | igual |
| `cpuopt_unsafe_ignore_standard_fpcr` | `true` | no se lee (la UI dice “32 bits only”) | `Unsafe_IgnoreStandardFPCRValue` |
| `cpuopt_unsafe_inaccurate_nan` | `true` | `Unsafe_InaccurateNaN` | igual |
| `cpuopt_unsafe_fastmem_check` | `true` | `fastmem_address_space_bits = 64` | no se lee |
| `cpuopt_unsafe_ignore_global_monitor` | `true` | `Unsafe_IgnoreGlobalMonitor` | igual |

No se bajó ninguno. Apagarlos no tocaría el perfil `Auto`, que es el de partida, y varios ya equivalen a quitar chequeos de dirección, NaN o del monitor global. El aviso de `cpuopt_unsafe_fastmem_check` habla de ejecución arbitraria si se elimina el chequeo.

## Qué no se hizo

- No hay build Windows ni medición PGO/LTO. `ENABLE_LTO` nace en OFF (`externals/cmake-modules/UseLTO.cmake`). `RemovePGO` solo quita `-fprofile-use` de targets no críticos.
- Línea B (AOT / LLVM IR / PR experimental) no se inicia. Dynarmic sigue siendo la ruta de este host.

estado: bloqueado (no Windows build, no PGO)
