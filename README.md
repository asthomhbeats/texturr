# texturr

Plugin VST3 de efectos: motor granular, modulacion ritmica (Fase 2) y UI pastel (Fase 3).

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
