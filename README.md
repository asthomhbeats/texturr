# texturr

Plugin VST3 de efectos granulares: 3 capas, freeze, filtros por capa, 4 moduladores,
carga de audio y presets.

## Uso rapido
- **Onda:** arrastra sobre ella para elegir de donde nacen los granos (izquierda = mas antiguo) y su tono.
- **Move / Speed / Range:** la posicion avanza, retrocede o vaga sola.
- **Mode (cada capa):** Cloud (nube de granos; "Smooth" evita los huecos), Loop (repite trozos al
  tempo, "Repeats") y Glitch (ademas los trastoca al azar, "Chance"). "Shape" endurece los cortes.
- **Texture (modo de capa):** colchon largo y difuso. "Chord" elige el acorde, "Blur" emborrona,
  "Shimmer" suma octavas, "Evolve" y "Phrase" mueven las notas (un paso por "Sync", o cada 2 s).
  "Accent" marca pasos fuertes y flojos.
- **Jitter:** disparo de exacto (0) a muy suelto (1).
- **Effects:** delay (con "Sync", la perilla Time muestra figuras), reverb y chorus tipo Juno (I, II, I+II).
  Van al final, asi que suenan con o sin capas.
- **Steps:** 16 pasos con Stutter, Repeat, Reverse, Tape stop, octavas, Gate, Crush y Sweep.
  Sigue al host; con el host parado corre a su tempo.
- **Layer A/B/C, Effects, Modulation:** paginas. "More controls" muestra el resto.
- **Dado / Undo:** ajustes al azar y vuelta atras.
- **Presets:** el boton del nombre los lista por categoria; "Save" pide nombre y categoria
  (puedes escribir una nueva).
- **Theme:** skins Beige, Cafe, Night y Mint; cada color se puede cambiar. Import/Export skin.
- **Tamano:** 50, 70, 80, 100 o 120 %, o estirando la esquina. "Use N% as default" lo recuerda.
- **Freeze, Load audio, Live.** Doble clic en un control lo restablece.

Presets y ajustes se guardan en `~/Library/Application Support/texturr/` (macOS)
o `%APPDATA%\texturr\` (Windows).

## Descargar
En GitHub: Actions → la ultima ejecucion de "Compilar texturr" → Artifacts.
Copia `texturr.vst3` en:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/`

La build de Mac lleva firma ad-hoc (sin notarizar). Si el DAW la bloquea:
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/texturr.vst3`

## Compilar
Requiere CMake 3.22+, un compilador C++17 y conexion (descarga JUCE 8.0.13).

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release

## Licencia de JUCE
JUCE se usa bajo AGPLv3 o licencia comercial. Revisalo antes de distribuir el plugin.

## Instaladores

GitHub Actions genera `texturr-X.Y.Z-Mac.pkg` y `texturr-X.Y.Z-Windows.exe` y los deja en un
borrador en Releases. No van firmados: en Mac abre el `.pkg` con clic derecho > Abrir; en Windows,
"Mas informacion" > "Ejecutar de todas formas". Las imagenes salen de `installer/make_art.py`.
