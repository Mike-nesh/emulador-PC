# A09 · Input

Implementación de `karvex_keep_short_presses`, `karvex_stick_curve` y `InputCommon::Karvex::ListDevices`. Frames in flight se trata en `A07-imagen.md`. No hay medición de latencia.

## Qué tenía Eden

- El invitado muestrea HID en `NPad::RequestPadStateUpdate` (`GetNpadButtons`), teclado en `Keyboard::OnUpdate`, ratón en `Mouse::OnUpdate` / `DebugMouse::OnUpdate`, Home en `HomeButton::OnUpdate` y debug pad en `DebugPad::OnUpdate`.
- El estado de botón se actualiza por callback (`EmulatedController::SetButton`, `EmulatedDevices::SetKeyboardButton` / `SetMouseButton`). Si press y release ocurren entre dos muestras, la muestra ve solo el estado final y pierde el toque.
- `SanitizeStick` aplica offset, deadzone radial y range. No había curva.
- SDL3 ya enumera mandos. GameSir (`VID 0x3537`) solo aparecía como fabricante en la UI. El pump de 1 ms de Qt no se cambió.

## Cambios

### `karvex_keep_short_presses` (defecto `false`)

| Campo | Detalle |
| --- | --- |
| Problema | Un toque más corto que el periodo de muestreo HID no llega al invitado. |
| Evidencia | Las muestras leen el estado vivo; los callbacks pisan press y release antes de la siguiente muestra. |
| Implementación | Cola de máscaras (`MaskQueue`) que guarda transiciones en orden. La muestra invitada consume un estado por tick. UI sigue leyendo `GetNpadButtons` / `GetKeyboard` sin consumir la cola. Cubre npad, debug pad, Home, captura, teclado y botones de ratón. Con el flag apagado, las funciones `Sample*` llaman al getter original. |
| Coste | Una cola de hasta 8 máscaras por dispositivo y un mutex en la muestra. |
| Impacto medido | no medido |
| Riesgo | Si hay más de 8 flancos entre muestras, se conserva el último estado vivo. El servicio Capture de Eden sigue leyendo Home (`GetHomeButtons`); no se cambió ese cableado original. |
| Reversión | Flag en false o modo referencia. |

Punto de muestreo: `NPad::RequestPadStateUpdate` y los `OnUpdate` de teclado, ratón, Home y debug pad.

### `karvex_stick_curve` (defecto `0`, runtime)

| Campo | Detalle |
| --- | --- |
| Problema | Tras la deadzone la respuesta es lineal; no hay curva opcional. |
| Evidencia | Final de `SanitizeStick` en `input_converter.cpp`. |
| Implementación | 0 lineal (no toca x/y). 1 preciso: magnitud `m^2` (centro más suave). 2 responsive: `sqrt(m)`. Monótona en `[0,1]`, `f(0)=0`, `f(1)=1`, misma dirección. Se lee en cada `SanitizeStick`. |
| Coste | Una raíz y un escalado por stick cuando el valor no es 0. |
| Impacto medido | no medido |
| Riesgo | La curva 1 reduce sensibilidad central; la 2 la aumenta. Los extremos 0 y fondo de escala se conservan. |
| Reversión | Valor 0 o modo referencia. |

### `ListDevices` (API para la UI)

`src/input_common/karvex/device_info.h` expone la API que usa la biblioteca. `ListDevices` se puede llamar desde el hilo de UI: inicializa joystick/gamepad SDL si hace falta, no cierra el subsistema, y rellena nombre, GUID, conexión (`USB`/`Bluetooth`/vacío), backend (`XInput`/`HIDAPI`/`SDL`), layout, rumble y motion. Si el VID es `0x3537` y SDL da un nombre genérico, el nombre pasa a `GameSir Controller`.

## Flags

| Flag | Defecto | Efecto si false/0 |
| --- | --- | --- |
| `karvex_keep_short_presses` | false | getters y muestras originales |
| `karvex_stick_curve` | 0 | `SanitizeStick` original |
| `karvex_reference_mode` | false | ambos vuelven al original |

## No hecho a propósito

- Frames in flight / swapchain: ver `A07-imagen.md`.
- Poll de 1 kHz, busy-wait, turbo nuevo, macros.
- Firmware, drivers o mapeo global de GameSir.
- Cambiar el intervalo de `UpdateInputDrivers`.
- Reescribir el servicio Capture para que deje de leer Home.

## Pruebas pendientes (etapa II)

| Caso | Criterio |
| --- | --- |
| Flag de toques cortos apagado | Un tap entre muestras no aparece, igual que Eden |
| Tap press+release entre dos muestras, flag on | El invitado ve press una vez y release en la muestra siguiente |
| Release+press de un botón ya pulsado | Primero release, después press |
| Teclado y ratón, mismo patrón | Igual conservación de orden |
| Curva 0 | Valores idénticos a `SanitizeStick` original |
| Curva 1 y 2 | Extremos 0 y 1 intactos; 1 más suave al centro; 2 más viva |
| `ListDevices` con mando USB | Nombre, GUID, `USB`, backend y rumble coherentes con SDL |
| GameSir con nombre genérico | El nombre mostrado contiene GameSir |
| Hotplug | `ListDevices` refleja alta y baja sin cerrar el emulador |

estado: código implementado, pendiente de validar
