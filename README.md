# PURPLE DELAY — VST3 · Flakito Gil Prod

Delay estéreo moderno (C++ / JUCE 8). Formatos: **VST3** y **Standalone** (para probar rápido sin DAW).

## Qué incluye
- **TIME** 1–2000 ms (ajustable con la perilla o haciendo clic en la pantalla de valor y escribiendo el número).
- **SYNC + DIVISION**: sincroniza con el BPM del DAW (1/1, 1/2, 1/4, 1/8, 1/16, normal / con puntillo / tresillo). Si la división supera 2 s se divide a la mitad automáticamente.
- **MIX** 0–100 % (0 % = solo original, 100 % = solo efecto), **FEEDBACK** 0–95 % (con limitador suave interno: estable).
- **MODE**: Stereo, Mono, Ping Pong (cambio de modo sin clics).
- **LOW CUT / HIGH CUT** aplicados a las repeticiones (dentro del lazo de feedback: cada repetición se oscurece).
- **DUCKING**: el delay baja cuando entra la señal original y sube en los espacios.
- Cambios de TIME con interpolación Hermite + glide de 120 ms (sin clics, efecto cinta); todos los parámetros suavizados.
- Procesamiento en `float`, sin reservas de memoria en el hilo de audio, latencia 0, mono y estéreo.
- 8 presets de fábrica + guardado de presets propios (botón SAVE, flechas < >). Los presets de usuario se guardan en
  `%APPDATA%\Flakito Gil Prod\Purple Delay\Presets`.
- Estado completo guardado en el proyecto del DAW.
- Interfaz escalable (arrastra la esquina de la ventana).

## Requisitos (Windows 10/11)
1. **Visual Studio 2022** (Community) con la carga de trabajo *Desarrollo para el escritorio con C++*.
2. **CMake** 3.22+ (https://cmake.org/download).
3. **Git** (https://git-scm.com). CMake descarga JUCE 8.0.6 automáticamente.

## Compilar
Abre "x64 Native Tools Command Prompt for VS 2022" (o PowerShell) en esta carpeta:

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PurpleDelay_VST3
cmake --build build --config Release --target PurpleDelay_Standalone
```

La primera vez tarda varios minutos (descarga y compila JUCE).

## Dónde queda el VST3
```
build\PurpleDelay_artefacts\Release\VST3\Purple Delay.vst3
```
Es una carpeta (bundle VST3). Cópiala **entera** a:
```
C:\Program Files\Common Files\VST3\
```
(requiere permisos de administrador). El Standalone está en `build\PurpleDelay_artefacts\Release\Standalone\`.

## Probar en FL Studio
1. *Options → Manage plugins* → pulsa **Find installed plugins** (si hace falta, añade `C:\Program Files\Common Files\VST3` en *Plugin search paths*).
2. Busca "Purple Delay" (categoría Fx / Effects), márcalo con la estrella y cárgalo en un slot del Mixer.
3. Prueba: envía un loop de voz/dembow, sube MIX y FEEDBACK; activa SYNC y cambia el BPM del proyecto.
4. Guarda, cierra y reabre el proyecto: los parámetros deben restaurarse.

## Probar en Cubase
1. *Studio → VST Plug-in Manager* → botón de actualizar (o reinicia Cubase).
2. Inserta "Purple Delay" como Insert FX de una pista o en una pista FX (con MIX alto si es envío).
3. Comprueba SYNC con *Tempo* distinto y la automatización (modo Write) de TIME/MIX.

## Estructura
```
CMakeLists.txt
Source/
  Parameters.h          parámetros, divisiones, rangos
  PresetManager.h       presets de fábrica y de usuario
  PluginProcessor.*     AudioProcessor, estado, sincronía BPM
  PluginEditor.*        interfaz (AudioProcessorEditor)
  PurpleLookAndFeel.h   estilo negro / violeta neón
  DSP/DelayEngine.h     línea de retardo, feedback, filtros, ducking
```

## Licencia de JUCE
JUCE 8 es de doble licencia (AGPLv3 / comercial). Para distribuir o vender Purple Delay en binario necesitas una
licencia JUCE adecuada (Personal es gratuita bajo ciertos ingresos y muestra el aviso "Made with JUCE"): https://juce.com/get-juce

## Compilar con GitHub Actions (sin instalar nada)
El repositorio incluye `.github/workflows/build-windows.yml`. Cada `push` compila el VST3 en un servidor Windows:
1. Sube el proyecto a GitHub (rama `main`).
2. Pestaña **Actions** → ejecución más reciente → sección **Artifacts** → descarga `PurpleDelay-VST3-Windows`.
3. Descomprime y copia `Purple Delay.vst3` a `C:\Program Files\Common Files\VST3\`.

Para publicar una versión descargable en **Releases**:
```
git tag v1.0.0
git push origin v1.0.0
```
