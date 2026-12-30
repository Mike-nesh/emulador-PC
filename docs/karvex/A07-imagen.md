# A07 · Imagen, salida y frames in flight

Implementación real en la ruta Vulkan de presentación. Sin medición de FPS, latencia ni calidad. Impacto medido: no medido.

Resolución interna del invitado: no se toca. Cambiarla en caliente en Eden no es seguro.

## Lo que Eden ya tenía

- Presentación: `Layer::ConfigureDraw` aplica FXAA/SMAA, luego ReShade si está, luego FSR (EASU+RCAS) o SGSR. El filtro de ventana escala al layout. `PresentManager` copia el frame al swapchain.
- SMAA corre **antes** de FSR. En `layer.cpp` el antialiasing actualiza `source_image` y después FSR/SGSR leen esa vista.
- `fsr_sharpening_slider`: entero 0–200, defecto 25 (0 en Android). FSR hace `slider / 100` y `FsrRcasCon` interpreta ese valor en stops: **0 = máxima nitidez RCAS**. Un valor almacenado **más alto es más suave**. La UI usa `ReverseSlider` y multiplicador 0.5, así que el control visible más alto se ve más nítido. SGSR usa `2.0 - slider/200`: el mismo sentido, slider almacenado más alto = menos `EdgeSharpness`.
- Swapchain: `B8G8R8A8_UNORM` + `VK_COLOR_SPACE_SRGB_NONLINEAR_KHR`. El layout por defecto marca `is_srgb = false`. Los framebuffers invitados llegan como UNORM con valores ya codificados. FSR/FXAA/SMAA trabajan en ese espacio; RCAS deja `FsrRcasInput` vacío.
- Frames in flight: `image_count = min(swapchain.GetImageCount(), 7)`, atado al número de imágenes del swapchain. `GetRenderFrame` espera si no hay frame libre.
- `VK_ERROR_DEVICE_LOST` en acquire/present ahora llama `ReportLoss` y lanza. El submit de `CopyToSwapchainImpl` ya hacía lo mismo.

## Cambios

### 1. Pase CAS + contraste / saturación / exposición

| Campo | Contenido |
| --- | --- |
| Problema | No había nitidez CAS propia ni grade opt-in. Aplicar CAS encima de FSR/RCAS, SGSR o ScaleForce duplicaría el sharpening. |
| Evidencia | `layer.cpp` encadena AA → FSR/SGSR. ScaleForce afila en el pase de ventana. |
| Implementación | Un pase GLSL (`vulkan_karvex_grade.frag`) tras FSR/SGSR y antes del filtro de ventana. CAS se apaga si el scaler es FSR, SGSR/SGSR edge o ScaleForce. Contraste, saturación y exposición siguen pudiendo aplicarse. Si los cuatro controles son 0, no se crea el pase y corre el camino original. El shader opera en el mismo espacio codificado que el resto del present, sin linealizar ni pasar a sRGB otra vez. Recorte final a [0, 1]. Alpha intacto. |
| Coste | Un target RGBA16F por imagen de swapchain y un draw fullscreen cuando algún control no es 0. |
| Impacto medido | no medido |
| Riesgo | CAS a resolución de salida de FSR no aplica (CAS omitido). Grade sobre imagen ya nítida puede recortar. ScaleForce se detecta por el filtro, no por un pase propio en `Layer`. |
| Reversión | Dejar `karvex_cas_sharpness`, `karvex_contrast`, `karvex_saturation` y `karvex_exposure` en 0, o activar `karvex_reference_mode`. |

Shader validado con `glslangValidator -V --target-env spirv1.3` y `spirv-val`.

### 2. `karvex_output_height` y `karvex_dynamic_output`

| Campo | Contenido |
| --- | --- |
| Problema | Un tope de salida solo es honesto si reduce píxeles reales del present. La resolución interna no debe cambiar. |
| Evidencia | El frame de present se crea a `layout.width/height`. En Windows el swapchain sigue el tamaño de ventana (`currentExtent`). `CopyToSwapchainImpl` hace blit lineal del frame al swapchain. FSR/SGSR se construyen con `layout.screen`. Las layers no se reconstruían si solo cambiaba ese tamaño. |
| Implementación | En `Composite` de pantalla (no capturas ni screenshots) se escala el layout de present. Altura destino = min(ventana, tope) si el tope es > 0. Ancho y rect de pantalla se escalan igual. El frame queda más bajo; el blit lo sube al swapchain. Las layers se recrean si cambia `window_size`. `karvex_dynamic_output` usa histéresis sobre el intervalo entre `Composite`: baja de peldaño (1440/1080/720) tras ~45 frames lentos respecto a la media; sube tras ~90 frames rápidos. No baja de 720 salvo que la ventana ya sea menor. Cada cambio de altura recrea frames (`WaitIdle`), igual que un resize. |
| Coste | Menos píxeles en FSR/SGSR, composición y blit. Un hitch al cambiar de peldaño. |
| Impacto medido | no medido |
| Riesgo | El intervalo de `Composite` es tiempo de pared, no tiempo GPU. Un juego a 30 FPS estables no debería bajar si la media se asienta. El hitch de recreación es real. |
| Reversión | `karvex_output_height = 0` y `karvex_dynamic_output = false`. |

Ambas opciones tienen efecto real en el pipeline. No se finge un cambio de resolución interna. No hace falta retirarlas.

### 3. `karvex_frames_in_flight`

| Campo | Contenido |
| --- | --- |
| Problema | La cola de present estaba atada al número de imágenes del swapchain. |
| Evidencia | `SetImageCount` y `GetRenderFrame` en `vk_present_manager.cpp`. |
| Implementación | El pool de frames no cambia. Si el valor es 1–3, `GetRenderFrame` espera hasta que los frames en uso sean menos que ese tope (acotado al pool). 0 deja el tope original. `MaxExtraFrames` usa el mismo tope para frame generation. |
| Coste | Menos frames en vuelo; más espera del hilo de GPU si el present va atrasado. |
| Impacto medido | no medido |
| Riesgo | Tope 1 serializa present y compose. El hilo de present sigue devolviendo frames a `free_queue`; no se espera con `queue_mutex` tomado. |
| Reversión | `karvex_frames_in_flight = 0`. |

### 4. `DEVICE_LOST` en acquire/present

Llamadores de `Swapchain::AcquireNextImage` y `Swapchain::Present`: solo `CopyToSwapchainImpl`. `RecreateSwapchain` llama `swapchain.Create`, no acquire/present. `CreateSwapchainKHR` lanza con `vk::Check` si falla.

| Camino | ¿Quién llama CopyToSwapchain? | ¿Cubierto? |
| --- | --- | --- |
| Async (`async_presentation`) | `PresentThread` | Sí. El `try` envuelve `CopyToSwapchain`. `DEVICE_LOST` marca `device_lost`, se descarta el frame si el fence no señaló, y el frame vuelve a `free_queue`. El `jthread` no termina. |
| Sin async | `PresentManager::Present` en el hilo GPU | El `try` evita filtrar el frame. Relanza. El hilo GPU (`gpu_thread.cpp`) tampoco captura; igual que el submit del scheduler, que ya lanzaba `DEVICE_LOST`. |
| `RecreateSwapchain` | Desde `CopyToSwapchain` / `CopyToSwapchainImpl` | El throw de `Create` sube a los mismos `try`. |

`ReportLoss` en el hilo de present: ya ocurría en el submit de `CopyToSwapchainImpl` antes de este bloque. Duerme 15 s y, con `karvex_safe_cache`, borra cachés de driver. Durante esos 15 s el hilo de present retiene `swapchain_mutex`, así que `WaitPresent` espera. No hay espera circular: el hilo de present no pide un lock del hilo GPU. El borrado de archivos lo serializa `vulkan_device.cpp` (`karvex_cache_mutex` / `driver_cache_writes_blocked`).

Arreglo añadido: tras `device_lost`, `GetRenderFrame` no espera el fence para siempre (`Wait(0)` y solo `Reset` si señaló). Un fence que no llega a señalarse colgaría el hilo GPU.

| Campo | Contenido |
| --- | --- |
| Problema | Un throw en el `jthread` de present llama `std::terminate`. Un fence sin señalar cuelga `GetRenderFrame`. |
| Evidencia | `PresentThread`, `AcquireNextImage`, `Present`, `GetRenderFrame`. |
| Implementación | Captura en el hilo de present; bandera `device_lost`; frames siguientes se descartan sin volver a presentar; espera acotada del fence. |
| Coste | Tras la pérdida, 15 s en `ReportLoss` (ya existía en submit) y presentación detenida. |
| Impacto medido | no medido |
| Riesgo | El hilo GPU sin async sigue pudiendo terminar el proceso si nadie captura el relanzamiento, igual que el submit. |
| Reversión | El throw de swapchain se mantiene; la captura del present es la red de seguridad. |

## Flags y defectos

| Opción | Defecto | Semántica implementada |
| --- | --- | --- |
| `karvex_cas_sharpness` | 0 | 0–100. 0 apaga CAS. Se ignora si FSR, SGSR o ScaleForce están activos. |
| `karvex_contrast` | 0 | −20–20, porcentaje alrededor de 0.5. Runtime. |
| `karvex_saturation` | 0 | −20–20, porcentaje. Runtime. |
| `karvex_exposure` | 0 | −50–50, centésimas de stop (`exp2(v/100)`). Runtime. |
| `karvex_output_height` | 0 | 0 = tamaño de ventana. Si es menor, tope de altura del frame de present. |
| `karvex_dynamic_output` | false | Histéresis de altura de salida. No cambia resolución interna. |
| `karvex_frames_in_flight` | 0 | 0 = pool original. 1–3 = tope de frames de present en vuelo. |
| `karvex_reference_mode` | false | `KarvexValue` fuerza 0/false. |

Lectura con `Settings::KarvexValue`. Grade y CAS se releen cada frame porque son runtime.

## No hecho a propósito

- No se cambia la resolución interna ni `resolution_info`.
- No hay CAS extra si FSR/RCAS, SGSR o ScaleForce ya afilan.
- No hay frame generation, unlock de FPS ni pases temporales nuevos.
- OpenGL no entra en este bloque.

## Pruebas pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| Todos los grade a 0 | Misma ruta que Eden: sin pase KARVEX, sin recrear recursos de grade. |
| CAS 50, filtro bilineal | Imagen más nítida, sin segundo sharpening. |
| CAS 50 + FSR | CAS omitido; RCAS sigue mandado por `fsr_sharpening_slider`. |
| CAS 50 + SGSR o ScaleForce | CAS omitido. |
| Contraste/saturación/exposición ± | Cambio visible y reversible al volver a 0, sin lavar negros a ojo de forma grosera. |
| SMAA + FSR | SMAA antes de FSR; sin CAS KARVEX. |
| Ventana 4K, `karvex_output_height=1080` | Frame de present ~1080 de alto; swapchain al tamaño de ventana; capturas al layout original. |
| `karvex_dynamic_output` bajo carga | Baja de peldaño solo tras carga sostenida; hitch al recrear; vuelve a subir si el ritmo se recupera. |
| `karvex_frames_in_flight=1` y `=2` | No deadlock con async on/off, FIFO y mailbox. |
| Resize de ventana con tope activo | Sin cuelgue; layers y FSR al nuevo tamaño escalado. |
| Device lost en present (si se puede forzar) | Sin `terminate` del hilo de present; sin cuelgue eterno de `GetRenderFrame`. |
| `fsr_sharpening_slider` 0 vs 200 | 0 almacenado = RCAS más fuerte; 200 = más suave. La UI invertida debe coincidir. |

Pruebas unitarias: `src/tests/karvex/present_policy.cpp` (prefijo `present_`). Empaquetado de grade, omisión de CAS, tope/escala de layout, peldaños, histéresis y tope de frames in flight. Pasan en la suite completa.

estado: código implementado / pendiente de validar
