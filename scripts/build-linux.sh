#!/usr/bin/env bash
set -euo pipefail

APPIMAGETOOL_URL=https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage
APPIMAGETOOL_SHA=ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
RUNTIME_URL=https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64
RUNTIME_SHA=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
WGPU_LIB="${WGPU_LIB:-/usr/local/lib/libwgpu_native.so}"

cd "$(dirname "${BASH_SOURCE[0]}")/.."
name=blood-office-linux-x86_64
tree="dist/$name"
tools=target/linux-tools

fetch() {
  [ -f "$2" ] || curl -fsSL -o "$2" "$1"
  echo "$3  $2" | sha256sum -c --quiet -
}

[ "$(uname -sm)" = "Linux x86_64" ] || { echo "this script builds on Linux x86-64" >&2; exit 1; }
[ -f "$WGPU_LIB" ] || { echo "$WGPU_LIB not found, see scripts/linux-build-deps.sh" >&2; exit 1; }

rm -rf "$tree" dist/AppDir "dist/$name.tar.gz" "dist/$name.AppImage"
mkdir -p "$tools" "$tree"/{bin,lib,share/applications,share/icons/hicolor/512x512/apps,share/doc/blood-office/examples}

blood build office.main -o "$tree/bin/blood-office"
patchelf --set-rpath '$ORIGIN/../lib' "$tree/bin/blood-office"
install -m 755 "$WGPU_LIB" "$tree/lib/libwgpu_native.so"
cp packaging/linux/blood-office.desktop "$tree/share/applications/"
cp docs/assets/icon-512.png "$tree/share/icons/hicolor/512x512/apps/blood-office.png"
cp README.md CHANGELOG.md LICENSE packaging/linux/wgpu-native-LICENSE.MIT "$tree/share/doc/blood-office/"
cp examples/sample.{docx,xlsx,pptx,pdf,csv,md} "$tree/share/doc/blood-office/examples/"
tar -C dist --owner=0 --group=0 -czf "dist/$name.tar.gz" "$name"

mkdir -p dist/AppDir
cp -r "$tree" dist/AppDir/usr
ln -s usr/bin/blood-office dist/AppDir/AppRun
ln -s usr/share/applications/blood-office.desktop dist/AppDir/blood-office.desktop
ln -s usr/share/icons/hicolor/512x512/apps/blood-office.png dist/AppDir/blood-office.png
fetch "$APPIMAGETOOL_URL" "$tools/appimagetool" "$APPIMAGETOOL_SHA"
fetch "$RUNTIME_URL" "$tools/runtime" "$RUNTIME_SHA"
chmod +x "$tools/appimagetool"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$tools/appimagetool" --no-appstream --runtime-file "$tools/runtime" dist/AppDir "dist/$name.AppImage"
rm -rf dist/AppDir

ls -lh "dist/$name.tar.gz" "dist/$name.AppImage"
