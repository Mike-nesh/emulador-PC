# A06 · Compilador y planificador de comandos gráficos

Implementación de etapa I. Sin GPU, sin frametimes y sin medición. `impacto medido` queda en **no medido**.

## #4720

En el historial local, `1af3773aef` es `Merge pull request #4720 from lioncash/header` (`audio_core: Remove unnecessary inclusions`). No es el JIT de macros.

El PR de Eden `https://git.eden-emu.dev/eden-emu/eden/pulls/4720` (`[video_core/macro] JIT label tables and result fixes`, autor simply0001, abierto el 2026-11-13) **no está fusionado** en esta revisión. Describe tablas de etiquetas ajustadas al tamaño del macro y cinco divergencias JIT/intérprete. Esta pasada no incorpora ese parche tal cual: corrige en `macro.cpp` las divergencias que el código local todavía tiene.

## Lo que Eden ya tenía

- Empuje: `DmaPusher` → subcanal. Métodos `>= 0xE00` son macros (`Maxwell3D::CallMacroMethod`).
- Macros: HLE por hash, JIT x86-64 (`MacroJITx64Impl`) salvo `disable_macro_jit`, intérprete de respaldo.
- `StateTracker` marca suciedad por registro invitado y `Scheduler::InvalidateState` / `InvalidateCommandBufferState` reponen el estado dinámico al cambiar de command buffer. Los blit llaman `scheduler.InvalidateState()`.
- `UpdateGraphicsPipeline` y `UpdateDescriptorBufferChunk` ya omiten rebinds idénticos.
- `Scheduler` graba en orden FIFO; no hay grabación paralela de command buffers independientes.
- Pools: 4 command buffers, reciclados por tick.

La suciedad invitada no compara el payload Vulkan. Un rewrite del mismo viewport, o un registro que no cambia el valor traducido (p. ej. `line_width_smooth` con AA apagado), volvía a emitir el comando.

## Qué se implementó

### `karvex_skip_redundant_state` (default false)

Tras el dirty tracking original, se compara el payload Vulkan con el último emitido. Si coincide, no se graba el comando. El flag se lee una vez en el constructor de `RasterizerVulkan` con `Settings::KarvexValue`. En false, `ShouldSkip` devuelve false y no guarda nada: el camino original queda igual.

Invalidación conservadora del último payload:

- `StateTracker::InvalidateCommandBufferState` y `InvalidateState` (submit, blit, cambio de canal).
- `RasterizerVulkan::Clear` y `DispatchCompute`.

No se fusionan draws, no se reordenan, no se tocan barriers.

### `karvex_macro_verify` (default false)

La verificación en runtime ejecutando JIT e intérprete a la vez no es segura: ambos hacen `CallMethod` y duplicarían draws y escrituras. Un Maxwell3D mínimo sí puede existir sin rasterizer ni GPU completa (`MemoryManager` + `MaxwellDeviceMemoryManager` + `Host` stub); los tests usan eso para comparar el archivo de registros.

Con el flag en true:

- un programa vacío, con opcode desconocido, ALU inválida, branch fuera de rango, branch en delay slot o sin exit pasa al intérprete;
- el JIT restante se compila en modo conservador: sin `zero_reg_skip`, sin omitir `AddImmediate` dummy, sin fusionar `MoveAndSetMethod`, y con carry siempre materializado.

Con el flag en false el JIT sigue activo, pero las divergencias corregidas abajo aplican igual: son errores de traducción, no una optimización opcional.

El camino de referencia de A06 es `MacroInterpreterImpl` en `macro.cpp`. `docs/hw/gpu/macro` de envytools no existe (404). La ISA pública está en `envydis/macro.c`; `docs/hw/graph/fermi/macro.rst` es un stub. `demmt/macro.c` simula macros y deja el carry como `TODO: CF`.

### Correcciones JIT / intérprete

| Caso | Estado | Referencia |
| --- | --- | --- |
| `zero_reg_skip` | Conservado | ISA: `$r0` está cableado a 0 y la ALU siempre produce resultado. Intérprete: `GetALUResult(..., GetRegister(src_a), GetRegister(src_b))`. El skip viejo omitía `AND`/`NAND`/`ANDN` y `ADD r0, rS`, y `RESULT` quedaba viejo. El skip nuevo solo cubre `xor`/`or`/`add`/`sub` con `src_b == r0` y `src_a != r0`, que son identidad. |
| `immediate == 2` | Conservado | ISA: `MIMM` es un inmediato con signo de 18 bits; `add REG2, MIMM` suma el valor completo. Intérprete: `GetRegister(src_a) + opcode.immediate`. El JIT usaba `immediate > 2`, así que `+2` no se emitía. |
| Carry de resta | Revertido | El intérprete guarda `carry_flag = result < 0x100000000` (no-borrow) y `SBB` resta 1 cuando el carry es falso. envydis solo dice que hay carry para `adc`/`sbb`. demmt no actualiza CF. Sin polaridad de hardware, el JIT vuelve a `setc`/`sbb`/`setc`. |
| Incremento de método | Conservado | ISA: bits 0-11 son la dirección de método; `send` incrementa esa dirección. Intérprete: `method_address.address.Assign(...)` escribe solo 12 bits (`BitField::FormatValue` enmascara). Sin `and eax, 0xfff`, `0xFF0+0x20` deja bits en el incremento. |
| `optimize_for_method_move` | Conservado, con guarda extra | No es ISA: es un skip del JIT. El intérprete siempre ejecuta `MoveAndSetMethod` (`SetRegister` + `SetMethodAddress`). El skip solo es válido si la siguiente instrucción reescribe el mismo destino, no lo lee, no es delay slot de branch ni de `exit`, y no es un branch. |
| Exit en delay slot | Conservado | ISA: branch y `exit` tienen delay slot; el efecto llega después de la instrucción siguiente. Intérprete: `if (opcode.is_exit && !is_delay_slot)`. El JIT viejo, con `BRANCH_HOLDER` activo, saltaba el chequeo del delay slot y no tomaba el branch pendiente. |
| Tablas de labels | Revertido | `MAX_CODE_SIZE` es `0x10000`. `labels[pc+1]` en la última instrucción cabe en esa tabla si `code.size() < 0x10000`. Encoger a `code.size()+1` y recortar `jump_address` cambia un branch fuera de rango: antes índice en la tabla grande, después acceso fuera del vector o salto al final. Las tablas vuelven a `std::array<Label, MAX_CODE_SIZE>`. |

## Tablas por cambio

### Omitir estado Vulkan idéntico

| Campo | Contenido |
| --- | --- |
| Problema | Dirty tracking reemitía `vkCmdSet*` / topology / vertex input aunque el payload Vulkan no cambiara. |
| Evidencia | `ProcessDirtyRegisters` ensucia en cualquier write. `UpdateViewportsState` y el resto graban siempre que `Touch*` es true. `UpdateLineWidth` elige smooth/aliased después del dirty. |
| Implementación | `Karvex::LastBytes` + `EmittedDynamicState`. Comparación binaria del payload ya traducido. |
| Coste | Un `memcmp` por comando sucio; ~35 slots de 4 KiB en el rasterizer. |
| Impacto medido | no medido |
| Riesgo | Un pase que cambie estado dinámico sin invalidar dejaría un skip incorrecto. Por eso se invalida en submit, blit, clear, compute y cambio de canal. |
| Reversión | `karvex_skip_redundant_state=false` o `karvex_reference_mode=true`. |

### Verificación y fallback de macros

| Campo | Contenido |
| --- | --- |
| Problema | El JIT x86-64 divergía del intérprete; no había prueba diferencial en el árbol. |
| Evidencia | `Compile_ALU`, `Compile_AddImmediate`, `Compile_Read`, `Compile_Send`, `Compile_Branch`, `Compile_NextInstruction`. PR Eden #4720 abierto, no fusionado. |
| Implementación | Scanner + tests `cmd_*`. Flag: fallback a intérprete y JIT conservador. `KarvexMacroEnginesAgree` compara registros tras ambos motores. |
| Coste | Scan lineal al compilar el macro si el flag está on. El modo conservador emite más código. |
| Impacto medido | no medido |
| Riesgo | Los tests no cubren todos los programas de juegos. Un macro con draw real no debe usarse en `KarvexMacroEnginesAgree` (el rasterizer de test no existe). |
| Reversión | `karvex_macro_verify=false`. Las correcciones del JIT que siguen en el árbol permanecen; `disable_macro_jit` sigue forzando el intérprete. Carry de resta y tamaño de tablas de labels no se cambiaron. |

## Flags y defaults

| Flag | Default | Efecto |
| --- | --- | --- |
| `karvex_skip_redundant_state` | false | Omite comandos Vulkan de estado dinámico con payload idéntico. |
| `karvex_macro_verify` | false | Fallback a intérprete en programas dudosos y JIT conservador. |
| `karvex_reference_mode` | false | `KarvexValue` anula ambos. |

## No implementado

- Grabación paralela de command buffers: el scheduler es FIFO y los draws comparten estado; no hay independencia demostrable.
- Fusión o reordenación de draws: prohibido por el bloque.
- Descriptor indexing nuevo: el árbol ya tiene descriptor buffer / sets; no se cambió `vk_graphics_pipeline.cpp` ni `vk_pipeline_cache.cpp`.
- Reciclado extra de descriptor/command pools: ya van por tick del master semaphore.
- Cambio de prioridad del worker: el bloque pide no fijar realtime rígido; no se tocó.
- Ejecutar JIT e intérprete en cada macro de un juego: duplicaría efectos de `Send`.

## Casos pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| Flag skip off | Mismos comandos dinámicos que Eden de referencia en un capture. |
| Flag skip on, rewrite del mismo viewport | Un solo `vkCmdSetViewport` hasta que cambie el payload o se invalide. |
| Skip on, blit / clear / compute / submit | El draw siguiente reemite el estado dinámico. |
| Skip on, cambio de canal | Estado reemitido; sin restos del canal anterior. |
| `disable_macro_jit` | Intérprete; imagen igual. |
| JIT vs intérprete, macros sintéticos de los tests `cmd_macro` | `KarvexMacroEnginesAgree` verdadero, salvo secuencias `SUB`/`SBB` + `ADC`/`SBB`, donde la polaridad del carry sigue sin prueba de hardware. |
| `karvex_macro_verify` on, programa sin exit | Intérprete; no se JIT. |
| Juegos de humo (título cualquiera, sin reglas por ID) | Sin regresión visual ni cuelgue al encender cada flag por separado. |
| Reference mode | Ambos flags se comportan como apagados. |
