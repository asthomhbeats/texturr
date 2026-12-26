# texturr

Plugin VST3 de efectos granulares: 3 capas, freeze, filtros por capa, 4 moduladores,
carga de audio y presets.

## Uso rapido
- **Disco:** arrastra el circulo de la capa elegida. Horizontal = retardo, vertical = tono.
- **Layer A/B/C:** elige la capa que editas; "Layer on" la activa.
- **Freeze:** deja de grabar y juega con lo que ya esta en el buffer.
- **Load audio** (o arrastrar un archivo): lo usa en bucle como entrada. **Live** vuelve a la entrada.
- **Moduladores:** elige destino, capa y cantidad. Doble clic en cualquier control lo restablece.
- **Save / Open:** presets propios en archivos `.texturr`.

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
