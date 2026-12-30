# PRUEBAS-PENDIENTES

Etapa II de KARVEX (prompt 1.2). Nada de esta lista se ejecutó en la etapa I. No hay PASS, FAIL ni FPS.

Máquina prevista: Windows x64, Ryzen 7 5700G, Vega 8, 32 GB. Mismo commit, misma build Release, mismas opciones. Caché fría y caliente por separado. Varias repeticiones. No quedarse con la mejor pasada.

Material: homebrew propio o un juego que el dueño ya tenga en su PC. Este repositorio no incluye claves, firmware ni ROMs.

## Compilación

| Caso | Criterio | Estado |
| --- | --- | --- |
| Release Windows con el preset oficial | El binario arranca y el título de ventana dice KARVEX | NO EJECUTADO |
| Tema `karvex` | La ventana abre en grafito/ámbar. Si el `.qss` falla, Dark Colorful sigue en el selector | NO EJECUTADO |
| Icono `dist/karvex.ico` | Barra de tareas e icono de ventana usan la marca ámbar, no el de Eden | NO EJECUTADO |
| `ENABLE_UPDATE_CHECKER` | El binario no busca un Eden oficial | NO EJECUTADO |

## Caché (A01)

| Caso | Criterio | Estado |
| --- | --- | --- |
| Extensiones en el log | Aparecen `memory_budget`, `graphics_pipeline_library` y `pipeline_binary` con el valor real del driver. GPL y pipeline binary no cambian el render | NO EJECUTADO |
| Blob de otra GPU | `vulkan_pipelines.bin` de otro vendor/device/UUID se borra y el juego arranca con caché vacía | NO EJECUTADO |
| Corte al guardar | Matar el proceso mientras escribe no deja el blob anterior truncado a cero | NO EJECUTADO |
| `vulkan.bin` cortado | Un último registro incompleto se recorta. Los registros anteriores se reutilizan. No se borra el archivo entero | NO EJECUTADO |
| Tope 512 MiB | Al llegar al tope no crece más. Las partidas y la config no se tocan | NO EJECUTADO |
| Device lost | Tras `VK_ERROR_DEVICE_LOST` desaparecen `vulkan_pipelines.bin` y `vulkan_static_pipelines.bin`. `vulkan.bin`, saves y config siguen | NO EJECUTADO |

## Imagen (A07)

| Caso | Criterio | Estado |
| --- | --- | --- |
| Original | 1x, sin AA, filtro nearest, `frame_gen` apagado. La velocidad del juego no cambia | NO EJECUTADO |
| Enhanced | Sigue en 1x. SMAA + FSR. Un solo sharpen (el de FSR, 25). Sin CAS extra | NO EJECUTADO |
| Light | Resolución interna 3/4, sin AA. Es pérdida de calidad elegida, no el arranque | NO EJECUTADO |
| Texto y HUD | Comparar Original contra Enhanced en un menú con letras. Anotar halos. No hay cifra de FPS en esta ficha | NO EJECUTADO |

## Biblioteca y mando (A09, A10)

| Caso | Criterio | Estado |
| --- | --- | --- |
| Lista, cuadrícula, carrusel | Las tres vistas de Eden siguen abriendo el mismo juego | NO EJECUTADO |
| Favorito, recientes, buscar | Siguen los datos locales. No hay descarga de carátulas | NO EJECUTADO |
| GameSir | Se ve el nombre que reporta SDL. Desconectar y volver a conectar no deja el foco muerto | NO EJECUTADO |
| Sin mando | Teclado y ratón siguen navegando | NO EJECUTADO |
| Saves | La carpeta de partidas no se mueve | NO EJECUTADO |

## Motor que no se tocó

Estas rutas no tienen parche nuevo. La prueba es que el comportamiento de Eden se mantiene.

| Caso | Criterio | Estado |
| --- | --- | --- |
| ASTC | El defecto sigue en GPU + sin recompresión BC | NO EJECUTADO |
| Anisotropía | Sigue en Automatic. No está forzada a 16x | NO EJECUTADO |
| CPU | Dynarmic. Los `cpuopt_unsafe_*` no se apagaron ni se encendieron de más | NO EJECUTADO |
| Draws | El orden de dibujo no cambia | NO EJECUTADO |
| Frame generation | Sigue en el código de Eden y apagado. Los tres perfiles lo dejan apagado | NO EJECUTADO |
| Línea B | No hay backend AOT. No se prueba | NO INICIADO |

## Cómo anotar un resultado

Escribir PASS, FAIL o BLOQUEADO en la fila, con la build, el driver de Adrenalin y el commit. Un FAIL se pega en el chat con el log. No rellenar FPS sin un PresentMon o un contador del propio emulador en la misma escena.
