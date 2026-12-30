# A09 · Input (auditoría)

Solo lectura. No se tocó firmware, drivers del sistema, turbo, macros ni un poll nuevo. GameSir no se puede detectar aquí: no hay dispositivo. El VID `0x3537` solo aparece como fabricante de mando suelto en `IsControllerMaker` (`src/yuzu/main_window.cpp`). Sin GUID, modo XInput/HID ni USB/Bluetooth observados.

## Pump SDL / Qt

- Qt: `update_input_timer` a 1 ms llama `MainWindow::UpdateInputDrivers` → `InputSubsystem::PumpEvents` (`src/yuzu/main_window.cpp`, `src/input_common/main.cpp`). Ese intervalo ya existe; no se cambia ni se añade otro de 1 kHz.
- SDL: `SDLDriver::PumpEvents` hace `SDL_PumpEvents` si el driver inició. Los eventos salen por `SDL_AddEventWatch` → `HandleGameControllerEvent` (`src/input_common/drivers/sdl_driver.cpp`). No hay hilo propio de poll SDL; `start_thread` solo decide `SDL_Init` / `SDL_QuitSubSystem`.
- `UpdateEngine::PumpEvents` alterna un botón falso para forzar updates periódicos. No es lectura de mando.
- Teclado y ratón entran por Qt (`GRenderWindow::keyPressEvent` / `keyReleaseEvent` / `mousePressEvent` en `src/yuzu/bootmanager.cpp`), no por ese timer. El auto-repeat de Qt se ignora.
- Joy-Con HID propio: hilo con `SDL_hid_read_timeout` de 3 ms (`src/input_common/helpers/joycon_driver.cpp`). No es 1 kHz y no se toca.
- `yuzu_cmd` también llama `SDL_PumpEvents` en el bucle de la ventana SDL3.

## Deadzone y sticks

- Stick SDL: deadzone por defecto 0.15 (0–1), range 0.95 (0.25–1.50), offset e invert por eje (`CreateStickDevice` en `src/input_common/input_poller.cpp`). El eje Y se invierte si el engine es `"sdl"`.
- Eje suelto y gatillo: deadzone por defecto 0.
- La curva se aplica en `SanitizeStick` / `SanitizeAnalog` (`src/hid_core/frontend/input_converter.cpp`): offset, escala, zona muerta radial y range. `SanitizeStick` usa solo deadzone y range del eje X para los dos ejes (TODO en el código).
- UI: sliders de deadzone y spin de range en `src/yuzu/configuration/configure_input_player.cpp`.

## Calibración

- Mandos SDL genéricos: no leen fábrica del aparato. Centro y escala son `offset` / `range` del perfil.
- Joy-Con del driver propio: SPI de usuario y, si no hay, de fábrica (`GetLeftJoyStickCalibration` / derecha en `src/input_common/helpers/joycon_protocol/calibration.cpp`). El ring se estima en caliente; el driver lo marca como pendiente (`joycon_driver.cpp`).

## Hotplug

- `SDL_EVENT_JOYSTICK_ADDED` → `InitJoystick`; `REMOVED` → `CloseJoystick` deja el hueco y pone el handle a null (`sdl_driver.cpp`).
- Si vuelve el mismo GUID, se reutiliza el puerto libre. No se midió reconexión real.

## Texto “Bypass Steam Input”

El comportamiento no cambia. `console_bypass_steam` sigue en false y solo actúa al arrancar, bajo Steam y en modo consola (`SDLDriver::SDLDriver`, `settings.ixx`). Entonces vacía `SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES`.

Cadenas mezcladas en `configure_player_assignment.cpp`:

- La nota del interruptor ya dice KARVEX.
- «Restart Eden to apply this change.», el tooltip y el texto «Steam Controller» siguen diciendo Eden.
- `SDL_HINT_APP_NAME` sigue siendo `"Eden"`.

## No hecho

Sin turbo nuevo (el flag `turbo` de botón ya estaba en `input_poller.cpp` y no se usa aquí), sin macros, sin firmware, sin poll de 1 kHz añadido, sin latencia medida, sin GameSir.

estado: bloqueado
