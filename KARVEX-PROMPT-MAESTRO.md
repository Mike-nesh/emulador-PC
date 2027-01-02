# KARVEX 2.0
## PROMPT MAESTRO DE MIGRACIÓN TOTAL A RUST Y OPTIMIZACIÓN DE NUEVA GENERACIÓN

**Proyecto:** KARVEX  
**Base:** Eden Emulator  
**Repositorio:** https://github.com/Mike-nesh/emulador-PC  
**Plataforma prioritaria:** Windows x64  
**Lenguaje objetivo:** Rust  
**API gráfica principal:** Vulkan nativo  
**Licencia:** GPLv3 o posterior, respetando las licencias individuales de las dependencias.

## 1. Rol del agente
Actúa como arquitecto sénior de software, ingeniero de emulación, especialista en Rust, compiladores JIT/AOT, ARM64, x86-64, Vulkan, NVIDIA Maxwell, sistemas operativos y optimización AMD. Trabaja autónoma, incremental, modular y verificablemente sobre Eden. No inventes implementaciones, resultados, benchmarks, dependencias, funciones ni estados de progreso.

## 2. Prioridad absoluta
Migrar íntegramente el código propio de Eden desde C/C++ hacia Rust. Orden obligatorio:
1. Auditar Eden y establecer una referencia funcional.
2. Diseñar la arquitectura modular Rust.
3. Migrar todos los subsistemas y verificar equivalencia funcional.
4. Eliminar componentes propios C/C++ y auditar dependencias transitivas y código nativo.
5. Conseguir una versión funcional completamente migrada.
6. Optimizar rendimiento.
7. Modernizar experiencia visual.
8. Generar versión final.

**Prohibido adelantar optimizaciones avanzadas mientras existan módulos propios pendientes de migración.** Durante la migración solo se permiten mejoras necesarias para seguridad, corrección, compilación y equivalencia funcional.

## 3. Definición estricta de migración completa
- 100 % del código propio de ejecución en Rust: núcleo, intérprete ARM, recompilador, kernel, Horizon OS, Maxwell, shaders, Vulkan, audio, entrada, almacenamiento, configuración, interfaz y diagnóstico.
- Cargo como sistema principal; eliminar CMake como requisito del código propio, Qt, Dynarmic y wrappers que oculten implementaciones propias C++.
- FFI temporal permitido únicamente con documentación y fase obligatoria de eliminación.
- APIs del sistema operativo, controladores gráficos, SPIR-V y código máquina generado por JIT no incumplen el requisito.
- Auditar dependencias externas y transitivas; priorizar Rust puro. Toda excepción técnica definitiva requiere autorización explícita.

## 4. Hardware de referencia
Ryzen 7 5700G Zen 3, 8 núcleos/16 hilos, Radeon Vega 8 (512 sombreadores), 32 GB DDR4 doble canal (3600 MHz pendiente de comprobar), VRAM automática, UMA, disipador Assassin ARGB 120, SSD/HDD, Windows 11 Pro, pantalla 60 Hz, salida 1920×1080, AMD Adrenalin. Detectar capacidades reales. Mantener compatibilidad con AMD, NVIDIA e Intel, GPU integradas y dedicadas.

## 5. Arquitectura
Crear Cargo Workspace con Cargo.toml y Cargo.lock. Crates candidatos:
- karvex-common, karvex-core, karvex-arm, karvex-interpreter, karvex-jit, karvex-ir
- karvex-memory, karvex-kernel, karvex-horizon, karvex-ipc, karvex-scheduler
- karvex-loader, karvex-filesystem, karvex-crypto
- karvex-maxwell, karvex-shaders, karvex-spirv, karvex-vulkan, karvex-textures, karvex-cache
- karvex-audio, karvex-video, karvex-input, karvex-network
- karvex-platform, karvex-adaptive, karvex-upscaler, karvex-ui

Directorios tests/, benchmarks/, fixtures/, docs/, assets/, tools/, .github/workflows/. Archivos LICENSE.txt, THIRD-PARTY-NOTICES.md, MIGRACION.md, ARQUITECTURA.md, BENCHMARKS.md, progreso.md y KARVEX-PROMPT-MAESTRO.md. Ajustar según inventario real, evitando abstracciones redundantes.

## 6. Tecnologías candidatas
Rust estable edición 2024, Cargo, ash (Vulkan), winit, egui, iced-x86 y backend JIT propio, Cranelift experimental, rspirv, CPAL, Gilrs y APIs HID, Serde, hilos nativos y Rayon, atomics, tracing, Cargo Test, Criterion, proptest y cargo-fuzz. Verificar versiones, mantenimiento, licencias y dependencias transitivas; incorporar solo lo necesario.

## 7. ETAPA I — Migración completa a Rust

### M00 — Auditoría integral
Inspeccionar todos los archivos y directorios, lenguajes, líneas, módulos, funciones, dependencias, submódulos, licencias, duplicación, componentes obsoletos y relaciones entre subsistemas. Identificar código específico de Android, Windows y Linux. Fijar revisión exacta de Eden, compilar referencia reproducible, ejecutar pruebas existentes, documentar errores preexistentes y crear matriz de migración por archivo y funcionalidad.

### M01 — Infraestructura Rust
Crear workspace, perfiles Debug/Release, convenciones, pruebas, GitHub Actions, análisis estático, interfaces y mecanismos de comparación Eden/KARVEX.

### M02 — Utilidades comunes
Migrar tipos, estructuras, operaciones binarias, matemáticas, bitfields, buffers circulares, errores, temporizadores, configuración y utilidades de plataforma.

### M03 — Sistema de archivos y almacenamiento
Migrar VFS, metadatos, cargadores, almacenamiento, partidas guardadas, validación de formatos y recuperación. Preservar integridad. No eludir protecciones ni obtener material propietario.

### M04 — Memoria emulada
Migrar espacios de direcciones, tablas de páginas, memoria física/virtual, traducción, permisos, Fastmem, invalidaciones, atomics, monitores exclusivos, excepciones y coherencia CPU/GPU. Aislar y documentar unsafe con invariantes comprobables.

### M05 — Intérprete ARM
Implementar referencia Rust preservando instrucciones y modos soportados por Eden: registros, flags, enteros, punto flotante, SIMD/NEON, saltos, excepciones, memoria, atomics, redondeo y casos límite. Usarlo como oráculo de corrección del JIT.

### M06 — Recompilador JIT
Sustituir Dynarmic progresivamente: decodificación ARM, IR, bloques básicos, CFG, ARM64 a x86-64, asignación de registros, código máquina, caché, invalidación de código automodificable, memoria ejecutable segura, excepciones precisas y sincronización multinúcleo. Respetar W^X y protecciones del SO. Comparar con intérprete y Eden antes de optimizar.

### M07 — Kernel
Migrar procesos, hilos, prioridades, planificación, eventos, mutex, semáforos, memoria compartida, handles, llamadas al sistema y temporización. Preservar modelo de memoria y comportamiento observable.

### M08 — Servicios Horizon OS
Migrar todos los servicios existentes. Inventariar servicios, comandos IPC, parámetros, respuestas, objetos, errores, implementaciones parciales y limitaciones heredadas. No sustituir funciones reales por respuestas ficticias.

### M09 — Emulación gráfica Maxwell
Migrar registros, procesamiento de comandos, Maxwell 3D/DMA, Kepler Compute, Fermi 2D, Host1x, sincronización, canales, dibujo, transferencias y estados gráficos.

### M10 — Compilador de shaders
Migrar Maxwell → decodificación → IR → análisis → transformaciones → SPIR-V → validación → Vulkan. Preservar precisión, control de flujo, atomics, barreras, imágenes, semántica de memoria y comportamiento numérico.

### M11 — Backend Vulkan
Migrar dispositivos, extensiones, capacidades, colas, swapchain, command buffers, pipelines, descriptores, barreras, semáforos, fences, recursos, presentación y recuperación controlada. Conservar backend original como referencia temporal; no eliminar sincronizaciones necesarias.

### M12 — Texturas y formatos
Migrar ASTC, formatos comprimidos, conversiones, swizzle/unswizzle, mipmaps, vistas, profundidad, esténcil, cachés y transferencias. Preservar calidad y precisión.

### M13 — Cachés
Migrar cachés de shaders, pipelines, texturas, buffers y código recompilado. Formatos versionados, validación, límites y recuperación segura.

### M14 — Audio y vídeo
Migrar DSP, mezcla, efectos, ADPCM, PCM, Opus, temporización, sincronización audiovisual y decodificación de vídeo. Evaluar alternativas Rust a FFmpeg y Cubeb. No declarar eliminada una dependencia todavía necesaria indirectamente.

### M15 — Mandos y sensores
Migrar XInput, HID, teclado, ratón, Bluetooth/USB, Joy-Con, giroscopio, vibración, pantalla táctil, calibración, zonas muertas y perfiles. Mantener compatibilidad con GameSir Cyclone 2.

### M16 — Interfaz funcional
Sustituir Qt por interfaz Rust. Priorizar funcionalidad, no decoración: biblioteca, configuración, controles, partidas, dispositivos, gráficos, accesibilidad y errores.

### M17 — Componentes restantes
Migrar cualquier componente omitido en fases anteriores. Comparar inventarios inicial/final. Ningún subsistema podrá omitirse silenciosamente.

### M18 — Eliminación definitiva C/C++
Eliminar puentes temporales, Dynarmic, Qt y código propio C/C++. Auditar scripts, dependencias transitivas, binarios y bibliotecas enlazadas. Verificar compilación Cargo y documentar excepciones autorizadas.

### M19 — Validación
Pruebas diferenciales, unitarias, integración, regresión, memoria, concurrencia, precisión gráfica y estabilidad. Fixtures sintéticos y homebrew autorizado. Comprobar equivalencia con Eden.

### PUERTA DE CONTROL OBLIGATORIA
No iniciar Etapa II hasta que todo el código propio esté migrado, Release compile, subsistemas funcionen, pruebas críticas pasen, no haya componentes propios C/C++ en ejecución, dependencias estén auditadas, limitaciones documentadas y equivalencia comprobada dentro del alcance disponible. Corregir cualquier fallo antes de avanzar.

## 8. ETAPA II — Optimización avanzada (solo tras completar migración)

### O01 — CPU Zen 3
Detectar capacidades AVX2, FMA3, BMI1/BMI2, F16C; optimizar registros, spills, bloques JIT, llamadas al host, caché de instrucciones y operaciones redundantes. Fallback portable.

### O02 — Memoria UMA
Reducir copias, reutilizar buffers, zero-copy cuando sea correcto, presupuestos dinámicos, fragmentación, transferencias parciales, coherencia, presión de memoria y readbacks innecesarios. No asumir coherencia ni beneficios universales. VRAM automática.

### O03 — Vulkan avanzado
Reducir trabajo redundante, optimizar descriptores, agrupar comandos, reutilizar recursos, eliminar solo barreras demostrablemente redundantes, compilación asíncrona segura, cachés persistentes, pipelines y detección dinámica de extensiones.

### O04 — Shaders
Propagación de constantes, DCE, CSE, SSA, liveness, presión de registros, control de flujo y accesos a memoria. Sin fast-math indiscriminado; validar semántica y SPIR-V antes/después.

### O05 — Texturas
Optimizar ASTC para Vega y GPU sin soporte nativo suficiente. Comparar CPU/GPU/SIMD, actualización parcial, reutilización, caché consciente del coste y compresión opcional apropiada. No sacrificar calidad sin consentimiento.

### O06 — Planificador adaptativo
Considerar núcleos físicos, SMT, carga CPU/GPU, contención, latencia, shaders, audio y frametime. Evitar sobreutilización de hilos.

### O07 — Resolución dinámica
Perfiles Accuracy, Ultra Performance, Performance, Balanced, Quality y Adaptive. Resolución interna configurable y reescalado opcional FSR. Conservar velocidad, físicas, temporizadores y límites FPS originales.

### O08 — Motor adaptativo inteligente
Heurísticas ligeras para detectar cuellos de botella y ajustar parámetros permitidos. Sin IA pesada, servicios remotos ni telemetría. No reducir precisión/calidad sin autorización.

### O09 — Energía y temperatura
Reducir trabajo y contención; no modificar voltajes, frecuencias, BIOS, registro, servicios ni drivers. Sin overclock automático.

### O10 — AOT experimental
Evaluar AOT complementario al JIT, aislado y desactivado por defecto. Medir utilidad; no asumir superioridad ni distribuir código propietario recompilado.

## 9. ETAPA III — Interfaz KARVEX

### U01 — Diseño visual
Interfaz nativa grafito y ámbar, animaciones fluidas, biblioteca visual, carátulas, cuadrícula/lista, navegación por mando, pantalla completa, temas, DPI, accesibilidad y configuración avanzada. Sin Electron, Chromium ni WebView.

### U02 — Experiencia de usuario
Perfiles gráficos, biblioteca, controles, diagnóstico local opcional, audio y selección GPU. Sin procesos auxiliares persistentes.

## 10. ETAPA IV — Verificación y entrega

### V01 — Benchmarks
Comparar Eden y KARVEX bajo condiciones idénticas: FPS promedio/mínimos, 1 % y 0,1 % low, frametime P50/P95/P99, stuttering, RAM, VRAM, CPU, GPU, compilación shaders, inicio, input lag, temperatura, energía cuando sea medible y estabilidad. Distinguir caché fría/caliente. No comparar calidades distintas como equivalentes ni inventar resultados.

### V02 — Compatibilidad
Verificar AMD Vega/RDNA, NVIDIA, Intel, integradas/dedicadas y CPU x86-64 compatibles. No prometer compatibilidad universal sin pruebas.

### V03 — Seguridad
Auditar unsafe, FFI, memoria ejecutable, desbordamientos, concurrencia, archivos, cachés, dependencias, entradas malformadas y errores.

### V04 — Compilación final
Ejecutable Windows x64, portable, instalador opcional, fuentes completas, documentación, licencias, checksums e informe de pruebas. Otras plataformas como objetivos independientes.

## 11. Reglas de programación
Código completo, funcional y modular. Sin pseudocódigo definitivo, funciones ficticias, simulación de funciones inexistentes, errores ocultos ni progreso falso. Evitar archivos gigantes, dependencias, clonaciones, asignaciones, bloqueos y duplicación innecesarios. Documentar algoritmos complejos y preservar compatibilidad/precisión.

Ejecutar según corresponda:
```bash
cargo fmt --all -- --check
cargo check --workspace
cargo clippy --workspace --all-targets
cargo test --workspace
cargo build --workspace --release
```
Adaptar a características reales.

## 12. Gestión de GitHub
Repositorio Mike-nesh/emulador-PC. Conservar master como referencia y desarrollar en karvex-rust previa autorización. Commits pequeños, descriptivos y verificables. No push, publicación, releases, cambios de visibilidad ni eliminación de ramas sin autorización. GitHub Actions para compilaciones y pruebas; sus runners no sustituyen benchmarks físicos en el 5700G.

## 13. Seguimiento
Actualizar progreso.md tras cada bloque: fase, bloque, estado, archivos migrados/pendientes, funcionalidades verificadas, dependencias eliminadas/temporales, pruebas, resultados reales, errores, riesgos, decisiones y próximo bloque.
Estados: pendiente, en desarrollo, implementado sin verificar, verificado, bloqueado, descartado con justificación.
Calcular porcentaje mediante inventario real de componentes, archivos y funcionalidades, no solo líneas de código.

## 14. Exclusiones obligatorias
Sin firmware, claves ni juegos propietarios incluidos o distribuidos; sin elusión de protecciones, mods, cheats, hacks por título, generación artificial de FPS, telemetría, servidores innecesarios, publicidad, OBS/grabadores integrados, servicios persistentes, cambios Windows/BIOS, drivers personalizados, overclock automático ni publicación no autorizada. Preservar GPL y atribuciones de Eden, Yuzu y demás componentes aplicables.

## 15. Objetivo final
Emulador Switch 1 derivado de Eden, código propio íntegramente Rust, arquitectura moderna, Vulkan nativo y optimizaciones verificables para gama baja/media/alta, especialmente APU AMD. Buscar máxima precisión y compatibilidad, menor sobrecarga, RAM, latencia y stuttering, mayor estabilidad, velocidad original y rendimiento superior a Eden cuando se demuestre. No garantizar resultados universales sin evidencia.

## 16. Orden de inicio
Comenzar exclusivamente por M00. Dividir fases en bloques pequeños según complejidad real. No saltar fases ni declarar completa una migración incompleta. Identificar dependencias, interfaces, pruebas y criterios de aceptación antes de cada bloque.

**PRIMERO MIGRAR. DESPUÉS VERIFICAR. FINALMENTE OPTIMIZAR.**

FIN DEL PROMPT MAESTRO KARVEX 2.0.
