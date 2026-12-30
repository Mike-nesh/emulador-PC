# A10 · Biblioteca KARVEX

Código implementado. La ventana arranca en Windows con la biblioteca vacía. Falta validarla con juegos, mando y el equipo de referencia. No hay medición de rendimiento.

## Lo que Eden ya tenía

El frontend Qt ya listaba los juegos locales con `GameList` y `GameListModel`: lista, cuadrícula, carrusel, favoritos, búsqueda, tiempo de juego, menú contextual y arranque. Los metadatos y el icono salen del propio archivo. No hay descarga de carátulas.

La pasada anterior dejó marca KARVEX, tema grafito/ámbar e icono, y un menú de perfiles visuales. No había pantalla de héroe, ficha ni pie de mando.

## Lo implementado

Con `karvex_library` activo (lectura directa con `GetValue`, valor por defecto `true`) `MainWindow` oculta la lista clásica y muestra `KarvexLibrary`. El modelo sigue siendo el de `GameList`. La vista clásica vuelve con el menú KARVEX o con «Usar vista clásica».

La biblioteca separa repositorio (`LibraryRepository`), estado (`LibraryState`) y widgets. El filtro, el orden y los perfiles viven en `library_policy.h`, sin Qt.

Pantallas:

- Barra: logo geométrico ámbar, KARVEX, Biblioteca, Favoritos, Recientes, Ajustes, búsqueda e indicador de mando (`InputCommon::Karvex::ListDevices`).
- Héroe estático del juego seleccionado con título, tipo, title id, versión del tooltip local, tiempo y tamaño. Botones «Jugar» y «Opciones del juego».
- Cuadrícula virtualizada (`QListView` + delegado), borde ámbar, vista lista, orden alfabético o recientes, estado vacío con «Añadir carpeta», placeholder si falta arte, caché LRU de 64 miniaturas. El vacío distingue biblioteca sin juegos, búsqueda, favoritos y recientes.
- Pie con leyendas según `FaceLayout`. Sin mando: Enter, Esc, Ctrl+F, F.
- Ficha con jugar, jugar sin configuración propia, configurar, favorito, carpetas y el menú contextual que ya existía.
- Ajustes: Gráficos, Controles, Experimental, General. Guardan por `OnSaveConfig` / `SaveAllConfigValues`. Antes de abrir los ajustes completos o el diálogo de vibración se guardan los cambios pendientes, y al volver se recargan para no pisar lo editado fuera.

Al arrancar un juego se paran los temporizadores, se vacía la caché de miniaturas y se detiene la prueba de botones. Al salir se restaura la selección.

El diálogo Acerca de muestra el logo KARVEX y el texto «KARVEX, basado en Eden». Los enlaces de Eden se conservan.

## Cambios

| Cambio | Problema | Evidencia | Implementación | Coste | Impacto medido | Riesgo | Reversión |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Biblioteca nativa | La lista gris no es usable a distancia | `src/yuzu/game/game_list.cpp` | `src/yuzu/karvex/*` dentro de `MainWindow` | UI nueva; el modelo no cambia | no medido | Visibilidad de `game_list` | `karvex_library=false` |
| Perfiles visuales | Código duplicado y combo por índice | `main_window.cpp`, `configure_graphics.cpp` | `ApplyVisualProfile` y `itemData` con el enum | Bajo | no medido | Un perfil pisa resolución, AA, filtro, nitidez y apaga frame gen | Elegir valores a mano |
| Nitidez FSR | El slider de Eden está invertido | `shared_widget.cpp` `ReverseSlider`, rango 0–200, defecto 25 | La página guarda el valor interno; a la derecha hay más nitidez | Bajo | no medido | Confundir porcentaje mostrado con el entero guardado | Dejar 25 |
| Tema | `style.qss` citaba `:/qss_icons` y faltaba `star.png` en el qrc KARVEX | `dist/qt_themes/karvex/style.qrc` | El qrc apunta a los PNG existentes de qdarkstyle y colorful | Nulo | no medido | Recurso duplicado con el tema qdarkstyle | Restaurar el qrc anterior |
| Acerca de | El logo seguía siendo el de Eden | `aboutdialog.ui`, `about_dialog.cpp` | Logo geométrico propio y atribución | Bajo | no medido | Ninguno de motor | Restaurar el diálogo |

## Flags y valores

| Opción | Defecto | Semántica en esta UI |
| --- | --- | --- |
| `karvex_library` | true | Muestra la biblioteca nueva. Se lee con `GetValue`. |
| Perfil Original | — | 1x, sin AA, vecino más cercano, `fsr_sharpening_slider=25`, frame gen apagado. |
| Perfil Mejorado | — | 1x, SMAA, FSR, nitidez 25, frame gen apagado. |
| Perfil Ligero | — | 3/4, sin AA, vecino más cercano, nitidez 25, frame gen apagado. |
| `fsr_sharpening_slider` | 25 | Entero 0–200. El control de Eden invierte la apariencia: 25 se muestra como 88 %. |
| `karvex_output_height` | 0 | 0 = ventana; 720, 1080 o 1440. Es salida reconstruida, no resolución interna. |
| `karvex_cas_sharpness` | 0 | 0–100. La UI indica que CAS no sustituye a FSR si FSR está activo. |
| `karvex_contrast` / `saturation` | 0 | −20–20. |
| `karvex_exposure` | 0 | −50–50. |
| `karvex_dynamic_output` | false | Escala de salida dinámica. |
| `karvex_stick_curve` | 0 | 0 lineal, 1 precisa, 2 respuesta. |
| `karvex_reference_mode` | false | Interruptor maestro. El resto de flags KARVEX deja de aplicarse en el motor. |
| Resto de `karvex_*` | ver `settings.ixx` | La página Experimental los edita con descripción. `karvex_safe_cache` sigue en true por defecto. |

Resolución interna: 0=1/4 … 3=1x … 12=8x. AA: 0 ninguno, 1 FXAA, 2 SMAA. Filtro: 0 vecino más cercano, 6 FSR, 13 SGSR, 14 SGSR de bordes. Esos enteros coinciden con los enum y con el `itemData` del combo de Eden. La página de gráficos lista todos esos valores para no pisar un filtro o una escala que el combo corto no mostraba.

## No hecho

- La ventana se probó sin juegos y sin mando. Las pestañas, la búsqueda y el indicador de mando van en filas separadas, y la página se desplaza si no cabe. El mínimo es 480×320. Al arrancar, la biblioteca se muestra antes del aviso de claves. La etapa II con juegos sigue pendiente.
- No hay tests Catch2: la lógica pura vive en `src/yuzu/karvex` y el target `tests` no enlaza el frontend.
- No se reescribieron los menús clásicos ni se hizo reemplazo masivo de la cadena Eden.
- No hay descarga de carátulas, catálogo ni arte de los títulos ficticios del concepto.
- La prueba de botones lee el jugador 1 emulado y solo corre mientras la página Controles está visible.
- El remapeo completo abre los ajustes de Eden; no hay un diálogo de mapeo nuevo.

## Pruebas pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| Arranque con `karvex_library` true | Se ve la biblioteca KARVEX. La lista clásica no queda encima. |
| Menú «Biblioteca KARVEX» apagado | Vuelve la lista, cuadrícula o carrusel de Eden y abre el mismo juego. |
| Biblioteca vacía | Aparece «Añadir carpeta» y esa carpeta entra en `game_dirs`. |
| Favoritos y recientes | Favoritos solo muestra ids de `favorited_ids`. Recientes solo juegos con tiempo > 0. |
| Búsqueda | Filtra por título o ruta locales. No consulta la red. |
| Jugar y ficha | Arranca el archivo seleccionado. Configurar abre las propiedades por juego. |
| Menú contextual | Cada acción existente del listado clásico sigue haciendo lo mismo. |
| Mando | A/Enter juega, B/Esc vuelve, X enfoca búsqueda, Y cambia favorito. Las leyendas siguen el layout detectado. |
| Sin mando | Teclado y ratón navegan. El indicador dice «Sin mando». |
| Partida | Durante el juego no corren los temporizadores de la biblioteca. Al salir vuelve la misma selección. |
| Perfiles | Original, Mejorado y Ligero escriben los enum correctos. El combo de gráficos usa `itemData`, no el índice visible. |
| Nitidez | El slider a la derecha aumenta la nitidez. Guardar sin tocarlo deja 25. |
| Salida 1080 | El texto dice que la imagen se reconstruye. La resolución interna no cambia solo por esa opción. |
| Controles | La lista de dispositivos muestra nombre, conexión y layout. La prueba en vivo se detiene al salir de la página. |
| Tema KARVEX | Casillas, flechas y estrella de favoritos se ven. No faltan PNG del qrc. |
| Acerca de | Logo KARVEX y «KARVEX, basado en Eden». Licencia y enlaces de Eden siguen. |
| Guardado | Cerrar y abrir conserva `karvex_library`, favoritos y las opciones tocadas. |
| Filtro previo | Si Eden tenía Bicúbico o 5x, la página Gráficos los muestra y Guardar no los cambia a 1x. |
| Versión | Un tooltip en español con «Versión: x.y» muestra esa versión en el héroe. |
