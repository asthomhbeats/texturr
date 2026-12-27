#!/bin/bash
# Uso: installer/mac/build_pkg.sh VERSION  (tras compilar en Release)
set -euo pipefail
VERSION="$1"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="$(mktemp -d)"
mkdir -p "$WORK/root" "$WORK/resources" "$ROOT/dist"
ditto "$ROOT/build/texturr_artefacts/Release/VST3/texturr.vst3" "$WORK/root/texturr.vst3"

# Sin "relocatable": si no, el instalador escribiria sobre copias antiguas en otra carpeta
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist"
# (si pkgbuild no reconoce el .vst3 como bundle la lista sale vacia y no hay nada que cambiar)
/usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$WORK/component.plist" || true
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
    --identifier com.asthomhb.texturr.vst3 --version "$VERSION" \
    --install-location /Library/Audio/Plug-Ins/VST3 \
    --scripts "$ROOT/installer/mac/scripts" "$WORK/component.pkg"

cp "$ROOT/installer/LICENSE.txt" "$ROOT/installer/mac/welcome.txt" \
   "$ROOT/installer/art/background.png" "$WORK/resources/"
productbuild --distribution "$ROOT/installer/mac/distribution.xml" \
    --resources "$WORK/resources" --package-path "$WORK" "$ROOT/dist/texturr-$VERSION-Mac.pkg"
