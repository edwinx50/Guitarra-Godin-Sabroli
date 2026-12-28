# Guitarra Godin Sábroli (VST3)

Instrumento virtual de guitarra de nylon. C++17 + JUCE 8.0.8.

## Estado real
| Qué | Estado |
|---|---|
| Código, interfaz, motor, 30 presets | Completo |
| Compilado y probado en **Linux** (VST3, pruebas propias, pluginval nivel 10) | Sí |
| Compilado para **Windows** | **No todavía**: siga la sección siguiente |
| Probado en FL Studio, Cubase, Reaper, Studio One | **No** |
| Sonido | Síntesis por modelado físico. No son muestras grabadas de una Godin |

## 1. Obtener el VST3 para Windows

### Opción A: en la nube con GitHub (sin instalar herramientas)
1. Cree una cuenta en github.com y un repositorio nuevo.
2. Suba el **contenido** de esta carpeta. La web puede omitir la carpeta oculta `.github`: si ocurre,
   use *Add file > Create new file*, escriba `.github/workflows/build-windows.yml` y pegue el contenido del archivo.
3. Abra la pestaña **Actions**, elija *Compilar VST3 para Windows* (*Run workflow*) y espere a que termine.
4. Descargue el artefacto *Guitarra-Godin-Sabroli-VST3-Windows* y descomprímalo.

### Opción B: en su PC
1. Instale Visual Studio 2022 Community (carga *Desarrollo para el escritorio con C++*), CMake y Git.
2. Doble clic en `build_windows.bat`. La primera vez descarga JUCE (necesita internet).

## 2. Instalar en Windows
Copie **la carpeta completa** `Guitarra Godin Sabroli.vst3` a `C:\Program Files\Common Files\VST3\`
(pide permisos de administrador). El archivo va sin tilde para evitar problemas de rutas;
el nombre que muestra el plugin es «Guitarra Godin Sábroli».

## 3. Usar en FL Studio
1. *Options > Manage plugins > Find installed plugins*.
2. Marque *Guitarra Godin Sábroli* como favorito.
3. En el Channel Rack pulse **+** y elíjalo.
4. Toque con el ratón o con su teclado MIDI (configúrelo en *Options > MIDI settings*).

Cubase, Reaper y Studio One: reescanee los plugins VST3 y cree una pista de instrumento.

## 4. Manejo
- **Teclado:** clic o arrastre; más abajo en la tecla suena más fuerte. Flechas: octava (-2 a +2).
- **MIDI ON/OFF:** con OFF se ignora la entrada externa.
- **MIDI:** velocidad, sustain (CC64), pitch bend ±2 semitonos.
- **Engranaje:** ataque, release, sustain, posición de pulsación, brillo, cuerpo, ruido de dedo,
  estéreo, tiempo y repeticiones del delay, tamaño de sala y chorus.
- **Disquete:** guarda un preset de usuario (`.gsp`) en `%APPDATA%\GuitarraGodinSabroli\Presets`.
  Aparece al final de la lista.
- El proyecto del DAW guarda todos los parámetros. Los presets de fábrica no cambian la afinación.

## 5. Modificar o agregar sonidos
**Sin programar:** ajuste los controles y guarde con el disquete.

**Presets de fábrica:** `Source/Presets/FactoryPresets.cpp`. Cada fila es un nombre y 19 valores,
en el orden de `Source/Params.h`:
volumen (dB), tono, reverb, delay, bajos, medios, agudos (dB), ataque (ms), release (s), sustain (x),
pulsación (%), brillo, cuerpo, ruido, estéreo, tiempo delay (ms), repeticiones, sala, chorus.

Para añadir el 31: agregue la fila y cambie `numFactoryPresets` en `FactoryPresets.h` (y el `30` de la
primera prueba en `Tests/Tests.cpp`). Recompile.

**Timbre:** `Source/Engine/GuitarEngine.cpp` (cuerda y pulsación) y `Effects.cpp` (caja y efectos).

**Usar muestras reales más adelante:** grabe su guitarra (cada 2 o 3 semitonos, 3 o 4 intensidades,
WAV 48 kHz) y sustituya `GuitarEngine` por un reproductor de muestras. La interfaz y los presets
de efectos seguirían sirviendo. Ese reproductor no está incluido.

## Pruebas
    cmake -S . -B build -DSABROLI_TESTS=ON
    cmake --build build --config Release
y ejecute `SabroliTests`.

## Antes de distribuir o vender
- *Godin* es una marca registrada y el dibujo de la guitarra (recortado de su imagen de referencia)
  muestra su logotipo. Para uso público o comercial pida autorización o cambie nombre e imagen.
- Revise la licencia de JUCE (AGPLv3 o comercial): https://juce.com
- Las imágenes están en `Resources/` (`stage.png`, `brand.png`).
