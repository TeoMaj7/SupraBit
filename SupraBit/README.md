# SupraBit

Sampler de bateria VST3 de 16 pads (estilo FPC de FL Studio) con salida **8-bit / 16-bit**,
hecho con JUCE. Interfaz tipo boceto a lapiz sobre cuaderno.

## Funciones
- 16 pads (4x4), notas MIDI **36-51** (C1 - D#2), una voz por pad. Closed Hat corta al Open Hat.
- Kit sintetizado incluido (suena sin cargar nada). Arrastra WAV/AIFF/FLAC/OGG/MP3 sobre un pad,
  doble clic o clic derecho para cargar. Si sueltas varios archivos, se reparten en pads consecutivos.
- Por pad: PITCH, DECAY, ATTACK, CUTOFF, RESO, DRIVE, PAN, VOL + visor de forma de onda.
- S / M (solo / mute) por fila de pads.
- Master: **BIT DEPTH (8 / 16 bit)**, MASTER OUT, LO-FI CRUSH (reduccion de sample rate),
  COMPRESSOR y REVERB (arrastra el medidor arriba/abajo).
- Kits guardables (`.sbkit`) y estado completo dentro del proyecto de Reaper.
- Todos los controles son parametros automatizables.

## Compilar en GitHub (automatico)
1. Sube este proyecto a un repo de tu cuenta (ver comandos abajo).
2. En la pestana **Actions** corre "Build SupraBit" (se lanza solo con cada push).
3. Descarga el `.zip` desde *Artifacts* (Windows y macOS).
4. Para publicar un Release con los zips: `git tag v1.0.0 && git push --tags`.

```bash
git init
git add .
git commit -m "SupraBit v1.0"
git branch -M main
gh repo create SupraBit --public --source=. --push
# (sin gh:  git remote add origin https://github.com/TU_USUARIO/SupraBit.git && git push -u origin main)
```

## Compilar en local
Requisitos: CMake 3.22+, git, Visual Studio 2022 (Windows) o Xcode (macOS).
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DSUPRABIT_COPY_AFTER_BUILD=ON
cmake --build build --config Release --target SupraBit_VST3
```
Tambien se genera una version Standalone (`--target SupraBit_Standalone`) para probar sin DAW.

## Instalar
- **Windows:** copia `SupraBit.vst3` (carpeta) a `C:\Program Files\Common Files\VST3\`
- **macOS:** copia a `~/Library/Audio/Plug-Ins/VST3/` y, como no esta firmado, ejecuta:
  `xattr -cr ~/Library/Audio/Plug-Ins/VST3/SupraBit.vst3`
  (si hace falta: `codesign --force --deep -s - ~/Library/Audio/Plug-Ins/VST3/SupraBit.vst3`)
- **Reaper:** Options > Preferences > Plug-ins > VST > Re-scan. Inserta SupraBit en una pista
  y toca notas 36-51 (o clic en los pads).

## Licencia
JUCE se usa bajo AGPLv3 (o licencia comercial de JUCE). Si distribuyes SupraBit publicamente,
publica el codigo fuente bajo AGPLv3; para venderlo sin abrir el codigo necesitas licencia JUCE.
