# PRUEBAS-PENDIENTES

Matriz de la etapa II de KARVEX (prompt 1.2). Estados: PASS, FAIL, NO EJECUTADO, BLOQUEADO.

Los PASS marcados «VM» se obtuvieron en una máquina virtual Windows Server 2022 sin GPU. Valen como evidencia parcial y conviene repetirlos en el equipo de referencia.

## Comprobaciones ya ejecutadas

| Caso | Criterio | Estado |
| --- | --- | --- |
| Build Release con GCC 16.2, Ninja, CMake 4.5.2 y `-Werror` | Enlazan `eden.exe` y `tests.exe` | PASS (VM) |
| Suite completa `tests.exe` | 148 casos sin fallos | PASS (VM) |
| Casos nuevos `[karvex]` y `[shader]` | 65 casos sin fallos | PASS (VM) |
| `python tools/karvex/test_frametimes.py` | 4 pruebas sin fallos | PASS |
| `vulkan_karvex_grade.frag` | `glslangValidator -V --target-env spirv1.3` y `spirv-val` lo aceptan | PASS |
| Arranque en vacío | La ventana abre con título KARVEX y tema grafito/ámbar | PASS (VM) |
| Páginas de ajustes | Gráficos, Controles, Experimental y General abren | PASS (VM) |
| Guardar una opción experimental | `karvex_memory_budget=true` queda escrito en `qt-config.ini` | PASS (VM) |
| Alternar vista clásica y biblioteca | Ambas vistas aparecen y `karvex_library` se guarda | PASS (VM) |
| Cierre limpio | El proceso termina al cerrar la ventana | PASS (VM) |
| Build con clang-cl | Enlaza `eden.exe` | BLOQUEADO en la VM: no hay clang-cl ni Visual Studio |
| Build con `KARVEX_X86_64_V3=ON` | Enlaza y arranca en Zen 3 | PASS parcial (VM): enlazó `eden.exe` y `tests.exe` con `-march=x86-64-v3 -mtune=znver3`. `tests.exe` pasó 148 casos y la ventana abrió en un Xeon Platinum 8559C con AVX2. El arranque en Zen 3 sigue NO EJECUTADO. El chequeo de CPU corre al arrancar el emulador, después de los inicializadores estáticos |
| Vulkan al arrancar | Inicializa el dispositivo | BLOQUEADO en la VM: no hay driver Vulkan. Aparece «Vulkan initialization failed during boot.» y el emulador pasa a OpenGL |
| Cualquier prueba con GPU o juego | Ver tablas siguientes | BLOQUEADO en la VM, pendiente en el equipo de referencia |

## Procedimiento en el equipo de referencia

Equipo: Windows x64, Ryzen 7 5700G, Radeon Vega 8, 32 GB. Usa homebrew propio o juegos que ya tengas. Este repositorio no incluye claves, firmware ni ROMs.

1. Compila en Release siguiendo `docs/karvex/COMPILAR-WINDOWS.md` y ejecuta `tests.exe`.
2. Crea una carpeta `user` junto a `eden.exe` para aislar la prueba. Anota commit, versión del driver Adrenalin y resolución de ventana.
3. En `user/config/qt-config.ini`, sección `[Debugging]`, pon `record_frame_times=true`. Al cerrar el juego aparece un CSV en `user/log/`. El nombre tiene resolución de un minuto: renómbralo después de cada pasada. También sirven los CSV de PresentMon.
4. Elige una escena repetible y una duración fija. Mantén iguales resolución, opciones, energía y temperatura.
5. Referencia (A): `karvex_reference_mode=true`. Candidata (B): modo de referencia apagado y una sola opción KARVEX activa.
6. Haz al menos tres pasadas por lado, alternando A y B. Separa caché fría (elimina la caché de shaders del título desde su menú contextual) de caché caliente.
7. Analiza todas las pasadas, sin descartar las peores:

```sh
python tools/karvex/frametimes.py --fps 60 --a a1.csv a2.csv a3.csv --b b1.csv b2.csv b3.csv
```

8. Anota además tiempo de carga, memoria máxima, tamaño de la caché de shaders y cualquier diferencia visual.

Una pasada a menor resolución solo sirve para saber si limita la CPU o la GPU. Distingue la mejora sostenida de la reducción de tirones por primera compilación.

## A01 y A05 · Caché y pipelines

Detalle: `docs/karvex/A01-A05-cache-pipelines.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| `karvex_safe_cache=false` | `vulkan.bin`, `vulkan_pipelines.bin` y la caché estática se comportan como master: append, borrado entero ante error de lectura, sin comprobar UUID. | NO EJECUTADO |
| Archivo `vulkan.bin` cortado a mitad de registro, safe cache on | Se conservan los registros completos. No se borra el archivo entero. El juego arranca. | NO EJECUTADO |
| `code_size` o contadores enormes en un registro | No hay `bad_alloc` ni cuelgue. Se recorta o se descarta ese tramo. | NO EJECUTADO |
| Blob del driver de otra GPU o de otro UUID | No se pasa a `vkCreatePipelineCache` como caché válida. Se crea una caché vacía. El archivo ajeno se borra. | NO EJECUTADO |
| Cabecera que no es versión 1 | No se borra solo por eso. Si el driver la rechaza, se sigue con caché vacía. | NO EJECUTADO |
| Ruta de usuario con caracteres no ASCII | Se crea y se reemplaza `vulkan_pipelines.bin`. No queda un `.tmp` huérfano con nombre deformado. | NO EJECUTADO |
| `VK_ERROR_DEVICE_LOST` con dos títulos en `shader/` | Solo desaparece el `vulkan_pipelines.bin` del título activo y `vulkan_static_pipelines.bin`. El otro título, `vulkan.bin`, partidas y config siguen. Un flush o el destructor no recrean el blob borrado. | NO EJECUTADO |
| Presentación asíncrona y device lost | El hilo `VulkanPresent` captura la excepción y el proceso no termina por ese hilo. | NO EJECUTADO |
| Cambio de driver con warmup off | Las pipelines del disco se reconstruyen y el primer uso en juego vuelve a compilar. | NO EJECUTADO |
| Cambio de driver con warmup on | Tras la carga, un draw cuya clave solo difería en `driver_id`/`driver_version` encuentra la pipeline ya construida. `vulkan.bin` queda sin esas claves viejas ni duplicados. | NO EJECUTADO |
| Entrada con dynamic state distinto del device, warmup on | No se reconstruye en el warmup. El draw posterior compila por la ruta normal. Ningún draw se omite por el compactado. | NO EJECUTADO |
| `karvex_pipeline_workers=2` en una CPU de más de 3 hilos | El proceso tiene 2 hilos `VkPipelineBuilder`. Con 0, el número vuelve al original. | NO EJECUTADO |
| MoltenVK o AMD, safe cache on, mismo driver | La segunda ejecución reutiliza `vulkan_pipelines.bin`. Tras actualizar MoltenVK, el UUID cambia y la caché del driver se regenera. | NO EJECUTADO |

## A02 y A03 · Memoria y texturas

Detalle: `docs/karvex/A02-A03-memoria-texturas.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Flags en defecto / reference mode | Mismos umbrales de GC, un `Finish` por imagen, recompresión global, `mipLodBias` = invitado. | NO EJECUTADO |
| `karvex_memory_budget` con y sin `VK_EXT_memory_budget` | GC arranca cerca de budget−headroom; no oscila cada frame; staging libera más bajo presión; no hay OOM nuevo. | NO EJECUTADO |
| Flush de varias texturas sucias, `precise_readback` | Un wait; memoria invitada igual que el camino original; imagen limpia en la región no se pisa. | NO EJECUTADO |
| Read-after-write y write-after-read de RT | El juego ve los mismos bytes que en referencia. | NO EJECUTADO |
| Presión de VRAM, `cost_aware_textures` | ASTC/grandes sobreviven el primer recorte; en crítico sí bajan; no hay leak ni imagen negra por textura desaparecida. | NO EJECUTADO |
| ASTC sRGB 256², recompresión BC3, `safe_recompression` | Sigue BC. ASTC UNORM, 8×8 o 3D: RGBA8, sin bloques BC. | NO EJECUTADO |
| Sampler con mips + filtro, `lod_bias=25` | Bias invitado + 0.25, dentro del límite del device. Nearest sin filtro de mip: sin cambio. | NO EJECUTADO |
| Cierre a mitad de decode ASTC async | Sin escritura a imagen reciclada ni crash. | NO EJECUTADO |
| OpenGL + `safe_recompression` | Mismo resultado que en Vulkan para ASTC UNORM, 8×8 o 3D. | NO EJECUTADO |

## A04 · Shaders

Detalle: `docs/karvex/A04-shaders.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Flag apagado | El IR y el SPIR-V de un shader de prueba coinciden con la revisión anterior | NO EJECUTADO |
| Flag encendido, shader con ALU repetida | Menos instrucciones IR; `spirv-val` acepta el módulo Vulkan | NO EJECUTADO |
| Flag encendido, shader con stores/atomics/barreras | El número de esas ops no baja | NO EJECUTADO |
| Flag encendido, FP con `FTZ` frente a `None` | Siguen siendo dos operaciones | NO EJECUTADO |
| Comparar imagen/búfer original vs CSE en un título | Misma salida; si diverge, apagar el flag | NO EJECUTADO |
| Tiempo de `TranslateProgram` | Anotar mediana; no inventar cifras | NO EJECUTADO |

## A06 · Comandos y macros

Detalle: `docs/karvex/A06-comandos.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Flag skip off | Mismos comandos dinámicos que Eden de referencia en un capture. | NO EJECUTADO |
| Flag skip on, rewrite del mismo viewport | Un solo `vkCmdSetViewport` hasta que cambie el payload o se invalide. | NO EJECUTADO |
| Skip on, blit / clear / compute / submit | El draw siguiente reemite el estado dinámico. | NO EJECUTADO |
| Skip on, cambio de canal | Estado reemitido; sin restos del canal anterior. | NO EJECUTADO |
| `disable_macro_jit` | Intérprete; imagen igual. | NO EJECUTADO |
| JIT vs intérprete, macros sintéticos de los tests `cmd_macro` | `KarvexMacroEnginesAgree` verdadero, salvo secuencias `SUB`/`SBB` + `ADC`/`SBB`, donde la polaridad del carry sigue sin prueba de hardware. | PASS (sintético) |
| `karvex_macro_verify` on, programa sin exit | Intérprete; no se JIT. | NO EJECUTADO |
| Juegos de humo (título cualquiera, sin reglas por ID) | Sin regresión visual ni cuelgue al encender cada flag por separado. | NO EJECUTADO |
| Reference mode | Ambos flags se comportan como apagados. | NO EJECUTADO |

## A07 · Imagen y presentación

Detalle: `docs/karvex/A07-imagen.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Todos los grade a 0 | Misma ruta que Eden: sin pase KARVEX, sin recrear recursos de grade. | NO EJECUTADO |
| CAS 50, filtro bilineal | Imagen más nítida, sin segundo sharpening. | NO EJECUTADO |
| CAS 50 + FSR | CAS omitido; RCAS sigue mandado por `fsr_sharpening_slider`. | NO EJECUTADO |
| CAS 50 + SGSR o ScaleForce | CAS omitido. | NO EJECUTADO |
| Contraste/saturación/exposición ± | Cambio visible y reversible al volver a 0, sin lavar negros a ojo de forma grosera. | NO EJECUTADO |
| SMAA + FSR | SMAA antes de FSR; sin CAS KARVEX. | NO EJECUTADO |
| Ventana 4K, `karvex_output_height=1080` | Frame de present ~1080 de alto; swapchain al tamaño de ventana; capturas al layout original. | NO EJECUTADO |
| `karvex_dynamic_output` bajo carga | Baja de peldaño solo tras carga sostenida; hitch al recrear; vuelve a subir si el ritmo se recupera. | NO EJECUTADO |
| `karvex_frames_in_flight=1` y `=2` | No deadlock con async on/off, FIFO y mailbox. | NO EJECUTADO |
| Resize de ventana con tope activo | Sin cuelgue; layers y FSR al nuevo tamaño escalado. | NO EJECUTADO |
| Device lost en present (si se puede forzar) | Sin `terminate` del hilo de present; sin cuelgue eterno de `GetRenderFrame`. | NO EJECUTADO |
| `fsr_sharpening_slider` 0 vs 200 | 0 almacenado = RCAS más fuerte; 200 = más suave. La UI invertida debe coincidir. | NO EJECUTADO |

## A08 · CPU e I/O

Detalle: `docs/karvex/A08-cpu.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Flag I/O apagado | Misma secuencia de lecturas y mismo contenido que Eden | NO EJECUTADO |
| Lectura secuencial de un NCA grande | Bytes idénticos; EOF y offset final correctos | NO EJECUTADO |
| Lectura aleatoria | Sin prefetch; contenido idéntico | NO EJECUTADO |
| Archivo de solo lectura | Tamaño y mtime del archivo anfitrión intactos | NO EJECUTADO |
| `karvex_cpu_tuning` on/off | Misma salida de un homebrew que hace `IC IVAU` | NO EJECUTADO |
| CPU sin AVX2 con build v3 | Aborto con el mensaje KARVEX, sin instrucción ilegal previa | NO EJECUTADO |
| CPU Zen 3 con build v3 | Arranque normal | NO EJECUTADO. En la VM la ventana v3 abrió en un Xeon con AVX2; eso no sustituye el arranque en Zen 3 |
| Build con opción OFF | Arranca en CPU x86-64 sin v3 | NO EJECUTADO. La CPU de la VM tiene AVX2 |

## A09 · Input

Detalle: `docs/karvex/A09-input.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Flag de toques cortos apagado | Un tap entre muestras no aparece, igual que Eden | NO EJECUTADO |
| Tap press+release entre dos muestras, flag on | El invitado ve press una vez y release en la muestra siguiente | NO EJECUTADO |
| Release+press de un botón ya pulsado | Primero release, después press | NO EJECUTADO |
| Teclado y ratón, mismo patrón | Igual conservación de orden | NO EJECUTADO |
| Curva 0 | Valores idénticos a `SanitizeStick` original | NO EJECUTADO |
| Curva 1 y 2 | Extremos 0 y 1 intactos; 1 más suave al centro; 2 más viva | NO EJECUTADO |
| `ListDevices` con mando USB | Nombre, GUID, `USB`, backend y rumble coherentes con SDL | NO EJECUTADO |
| GameSir con nombre genérico | El nombre mostrado contiene GameSir | NO EJECUTADO |
| Hotplug | `ListDevices` refleja alta y baja sin cerrar el emulador | NO EJECUTADO |

## A10 · Biblioteca

Detalle: `docs/karvex/A10-biblioteca.md`.

| Caso | Criterio | Estado |
| --- | --- | --- |
| Arranque con `karvex_library` true | Se ve la biblioteca KARVEX. La lista clásica no queda encima. | PASS (VM) |
| Menú «Biblioteca KARVEX» apagado | Vuelve la lista, cuadrícula o carrusel de Eden y abre el mismo juego. | PASS parcial (VM): la lista clásica volvió y la biblioteca se restauró. Abrir el mismo juego sigue NO EJECUTADO |
| Biblioteca vacía | Aparece «Añadir carpeta» y esa carpeta entra en `game_dirs`. | PASS (VM): `C:/tmp/karvex-empty-games` quedó en la lista y en `qt-config.ini` |
| Favoritos y recientes | Favoritos solo muestra ids de `favorited_ids`. Recientes solo juegos con tiempo > 0. | NO EJECUTADO con juegos. Con la biblioteca vacía ambas pestañas muestran «No hay juegos en la biblioteca» |
| Búsqueda | Filtra por título o ruta locales. No consulta la red. | PASS parcial (VM): «zzz» no mostró red ni descargas. El filtro con juegos sigue NO EJECUTADO |
| Jugar y ficha | Arranca el archivo seleccionado. Configurar abre las propiedades por juego. | NO EJECUTADO |
| Menú contextual | Cada acción existente del listado clásico sigue haciendo lo mismo. | NO EJECUTADO |
| Mando | A/Enter juega, B/Esc vuelve, X enfoca búsqueda, Y cambia favorito. Las leyendas siguen el layout detectado. | NO EJECUTADO |
| Sin mando | Teclado y ratón navegan. El indicador dice «Sin mando». | PASS (VM): con la biblioteca vacía, Esc y «Volver a la biblioteca» salen de Ajustes y Ctrl+F enfoca la búsqueda |
| Partida | Durante el juego no corren los temporizadores de la biblioteca. Al salir vuelve la misma selección. | NO EJECUTADO |
| Perfiles | Original, Mejorado y Ligero escriben los enum correctos. El combo de gráficos usa `itemData`, no el índice visible. | PASS parcial (VM): Original, Mejorado y Ligero cambiaron resolución, AA y filtro en la página. Tras volver a Mejorado, `qt-config.ini` quedó en `resolution_setup=3`, `anti_aliasing=2`, `scaling_filter=6`, `frame_gen=false` |
| Nitidez | El slider a la derecha aumenta la nitidez. Guardar sin tocarlo deja 25. | PASS (VM): 25 se mostró como 88 %. Al llevar el slider a la derecha el texto pasó a 100 % y el valor guardado quedó en 0 |
| Salida 1080 | El texto dice que la imagen se reconstruye. La resolución interna no cambia solo por esa opción. | PASS parcial (VM): el texto dice que la salida se reconstruye. Al guardar 1080, la resolución interna de la página no cambió. No se midió un frame de juego |
| Controles | La lista de dispositivos muestra nombre, conexión y layout. La prueba en vivo se detiene al salir de la página. | PASS parcial (VM): la lista dijo «Ningún mando detectado. Teclado y ratón siguen activos.» No había mando que probar |
| Tema KARVEX | Casillas, flechas y estrella de favoritos se ven. No faltan PNG del qrc. | PASS parcial (VM): las casillas de Controles y Experimental y la flecha de Curva de stick se ven. La estrella de favoritos sigue NO EJECUTADO porque no hay juegos |
| Acerca de | Logo KARVEX y «KARVEX, basado en Eden». Licencia y enlaces de Eden siguen. | PASS (VM) |
| Guardado | Cerrar y abrir conserva `karvex_library`, favoritos y las opciones tocadas. | PASS parcial (VM): tras 20 reinicios siguieron `karvex_library=true`, la carpeta añadida y `fsr_sharpening_slider=25`. Favoritos sigue NO EJECUTADO |
| Filtro previo | Si Eden tenía Bicúbico o 5x, la página Gráficos los muestra y Guardar no los cambia a 1x. | PASS (VM): con `resolution_setup=9` y `scaling_filter=2`, la página mostró 5x y Bicúbico y Guardar los dejó iguales |
| Versión | Un tooltip en español con «Versión: x.y» muestra esa versión en el héroe. | NO EJECUTADO |

## Generales

| Caso | Criterio | Estado |
| --- | --- | --- |
| `ENABLE_UPDATE_CHECKER` | El binario no busca ni instala un Eden oficial | PASS (VM): la caché de CMake tiene la opción en OFF y `build.ninja` no define el símbolo. No se capturó tráfico de red |
| Perfiles Original, Mejorado y Ligero | `frame_gen` queda apagado y la velocidad del juego no cambia | NO EJECUTADO |
| Texto y HUD | Comparar Original y Mejorado en un menú con letras y anotar halos | NO EJECUTADO |
| Validation Layers | Sin errores nuevos frente al modo de referencia | NO EJECUTADO |
| Arranques y cierres repetidos | 20 ciclos sin crash ni deadlock | PASS (VM): 20 ciclos, cada uno terminó con código 0 |
| Ventana estrecha | La biblioteca conserva las etiquetas de navegación y de los botones | PASS (VM): a unos 525×430 las pestañas, Buscar, Sin mando, Jugar y Opciones siguen legibles. Añadir carpeta aparece al desplazar. La barra de estado de Eden se recorta a ese tamaño |
| Sesión larga | Una hora sin crecimiento continuo de memoria | NO EJECUTADO |
| Caché de laboratorio llena o corrupta | El juego arranca y la caché se recupera | NO EJECUTADO |
| DPI 100 %, 150 % y 200 % | La biblioteca no recorta controles | PASS parcial (VM): el DPI de Windows siguió en 96. Con `QT_SCALE_FACTOR` 1 y 1.5, pestañas, búsqueda, Jugar y Añadir carpeta se leen; a 1.5 el botón puede quedar bajo el borde hasta desplazar. A factor 2 las pestañas se leen y Añadir carpeta aparece al desplazar; el pie y la barra de estado quedan recortados. La pantalla de la VM es 1024×768 |
| Títulos largos y juegos sin portada | El texto se recorta bien y aparece el placeholder | NO EJECUTADO |
| Saves | Las partidas siguen en su carpeta y cargan igual | NO EJECUTADO |
| Captura externa, solo si ya se usa | Comparar con y sin ella. KARVEX no la integra | NO EJECUTADO |
| Línea B | No iniciada. No se prueba | NO EJECUTADO |

## Cómo anotar un resultado

Cambia el estado de la fila y añade build, driver y commit. En un FAIL guarda el log de `user/log/`. No anotes FPS sin una medición en la misma escena.
