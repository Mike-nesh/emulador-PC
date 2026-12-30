# A04 — Compilador Maxwell → SPIR-V

Implementación local. Sin GPU y sin medición de tiempo ni FPS. `impacto medido` = no medido.

## Flujo real

1. Maxwell se decodifica y se traduce a IR en `frontend/maxwell/` (`TranslateProgram`).
2. El IR es SSA de microinstrucciones (`frontend/ir/`).
3. Las pasadas viven en `ir_opt/` y se encadenan en `translate_program.cpp`.
4. El backend Vulkan emite SPIR-V con `Backend::SPIRV::EmitSPIRV`.
5. `vk_pipeline_cache.cpp` llama a `TranslateProgram` y luego a `EmitSPIRV`. El módulo SPIR-V es efímero: no hay caché de IR ni de SPIR-V.

Orden actual en `TranslateProgram`:

- bajadas fp64/fp16/int64 y barreras condicionales, según `HostTranslateInfo`
- `SsaRewritePass`
- `ConstantPropagationPass`
- `PositionPass`, `GlobalMemoryToStorageBufferPass`, `GeometryCompactionPass`, `TexturePass`
- `RescalingPass` si el escalado de resolución está activo
- **`CommonSubexpressionEliminationPass` solo si `karvex_shader_cse` es verdadero**
- `DeadCodeEliminationPass`
- `VerificationPass` si `renderer_debug`
- `CollectShaderInfoPass`, `LayerPass`, `VendorWorkaroundPass`

`MergeDualVertexPrograms` aplica la misma CSE, con el mismo flag, antes de su DCE.

## Lo que Eden ya tenía

| Pieza | Estado en esta revisión |
| --- | --- |
| SSA | `SsaRewritePass` |
| Propagación de constantes | `ConstantPropagationPass`: pliegues inmediatos, `x+0`, identidades lógicas con inmediato, bitcast inverso, cbuf iguales en algunas restas |
| DCE | `DeadCodeEliminationPass`: instrucciones sin usos y sin efectos |
| Identidades | `IdentityRemovalPass` existe y **no se llama** desde `shader_recompiler` |
| CSE | no había pasada de subexpresiones comunes |
| SPIRV-Tools / spirv-opt | no hay uso en `shader_recompiler` |
| `SpirvOptimizeMode` | enum y ajuste (`Never`/`OnLoad`/`Always`) en settings, UI y traducciones. **Ningún lector** en el recompilador, el backend SPIR-V ni `video_core`. El valor no cambia el SPIR-V emitido |

## Cambio: `karvex_shader_cse`

| Campo | Detalle |
| --- | --- |
| Problema | El IR puede repetir la misma operación pura en un bloque (ALU, bitcast, conversión, lectura de cbuf). ConstantPropagation no elimina esas repeticiones cuando los operandos no son inmediatos. |
| Evidencia en el código | No hay CSE en `ir_opt/`. DCE solo borra instrucciones muertas. `AreEqual` en constant_propagation ya trata dos `GetCbufU32` con el mismo banco y offset como el mismo valor, lo que confirma que las cbuf se consideran inmutables durante el sombreado. |
| Implementación | Pasada local al bloque en `src/shader_recompiler/karvex/shader_cse.cpp`. Lista blanca: lecturas `GetCbuf*`, composites, `Select*`, bitcasts/packs, ops de punto flotante, enteros/bits/comparaciones, lógicas y conversiones. CSE de enteros conmutativos canonicaliza el orden. Flotantes solo con mismos operandos, mismo orden y mismos flags (`FpControl`). No entra memoria con alias posible, atomics, barreras, derivadas, subgroup, imágenes, `Phi` ni `Undef*`. Tampoco instrucciones con pseudo-ops asociadas (`GetCarryFromOp` y similares). Tras CSE hay simplificaciones enteras que ConstantPropagation no cubre del todo: `x-0`, `x-x`, `x*1`, `x*0`, AND/OR/XOR con 0, `-1` o el mismo valor, desplazamientos por 0, `x==x`, `Select` con ambas ramas iguales, doble `BitwiseNot`, `ConvertU32(ConvertU64(x))`. Coste acotado: bloques de más de 4096 instrucciones se saltan; la tabla por bloque admite 2048 entradas. |
| Coste | Un recorrido extra por bloque al recompilar el shader, más un mapa hash. Solo con el flag activo. |
| Impacto medido | no medido |
| Riesgo | CSE de cbuf asume que el banco no cambia durante el draw/dispatch. CSE local no cruza bloques. Un bloque enorme queda sin optimizar. Identidades generadas por `ReplaceUsesWith` siguen el mismo camino que ConstantPropagation. |
| Reversión | `karvex_shader_cse=false` (valor por defecto) o `karvex_reference_mode=true`. Entonces no se llama la pasada y corre el camino original. |

Lectura del flag: `TranslateProgram` ya importa `common.settings`. Se usa `Settings::KarvexValue(Settings::values.karvex_shader_cse)`. No hizo falta tocar `HostTranslateInfo` ni `vk_pipeline_cache.cpp`.

## Flags y valores por defecto

| Flag | Tipo | Defecto | Semántica implementada |
| --- | --- | --- | --- |
| `karvex_shader_cse` | bool | false | Si es verdadero y no hay modo referencia, ejecuta CSE + simplificaciones enteras antes de DCE y de `CollectShaderInfoPass`. |
| `karvex_reference_mode` | bool | false | `KarvexValue` fuerza el flag anterior a falso. |
| `SpirvOptimizeMode` | enum | (ajuste existente) | Sigue sin efecto. No se cableó. |

## Qué no se hizo y por qué

- **SPIRV-Tools / validar con spirv-val antes y después.** El árbol no invoca spirv-opt. Añadir esa ruta exige enlazar SPIRV-Tools, elegir pasadas y un fallback al SPIR-V original. `SpirvOptimizeMode` está huérfano; cablearlo queda como propuesta.
- **CSE global / GVN entre bloques.** Hace falta análisis de dominancia y más coste de compilación.
- **Cargas globales, shared, local y storage.** Aunque `MayHaveSideEffects` sea falso en las cargas, un store o un atomic intercalado cambia el valor. Sin análisis de alias no se fusionan.
- **Atributos, `LaneId`, votos, shuffles, derivadas, imágenes.** Fuera de la lista blanca; las derivadas y subgroup dependen de la invocación vecina.
- **Fast-math y reescritura de flotantes (`x+0`, `x*1`, reasociación).** Pueden cambiar NaN, ceros con signo o redondeo. ConstantPropagation ya pliega algunos `FPAdd` con cero; esta pasada no añade más.
- **Presión de registros, liveness, especialización de variantes, emparejamiento de ops.** No hay un problema medido que justifique otra pasada ahora.
- **Llamar a `IdentityRemovalPass`.** Seguiría siendo un cambio global del IR emitido, también con el flag apagado.

## Pruebas añadidas

`src/tests/karvex/shader_cse.cpp`: lista blanca, deduplicación de `IAdd32` (incluido el orden conmutativo), no fusión de `LoadGlobal32`/`LoadSharedU32`, flotantes con flags distintos, flotantes idénticos, cbuf, identidades enteras y valores límite (`0xffffffff`), `UndefU32` sin fusionar, y un programa sintético que conserva una sola suma. El emisor SPIR-V no acepta `GetRegister`/`SetRegister`; esas instrucciones las quita el reescrito SSA del pipeline real, así que esta prueba no llama a `EmitSPIRV`. Los 9 casos de `[shader]` pasan y compilan con `-Werror`.

## Pendiente para la etapa II

| Caso | Criterio |
| --- | --- |
| Flag apagado | El IR y el SPIR-V de un shader de prueba coinciden con la revisión anterior |
| Flag encendido, shader con ALU repetida | Menos instrucciones IR; `spirv-val` acepta el módulo Vulkan |
| Flag encendido, shader con stores/atomics/barreras | El número de esas ops no baja |
| Flag encendido, FP con `FTZ` frente a `None` | Siguen siendo dos operaciones |
| Comparar imagen/búfer original vs CSE en un título | Misma salida; si diverge, apagar el flag |
| Tiempo de `TranslateProgram` | Anotar mediana; no inventar cifras |
