#!/usr/bin/env bash
set -euo pipefail

LLVM=20
WGPU=v29.0.1.1
WGPU_SHA=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a

[ "$(id -u)" = 0 ] || { echo "run as root on Ubuntu 22.04 or newer" >&2; exit 1; }
. /etc/os-release
export DEBIAN_FRONTEND=noninteractive
echo 'Acquire::Retries "8";' > /etc/apt/apt.conf.d/80-retries

apt-get update
apt-get install -y --no-install-recommends ca-certificates curl gnupg
curl -fsSL --retry 8 --retry-all-errors https://apt.llvm.org/llvm-snapshot.gpg.key | gpg --dearmor --yes -o /usr/share/keyrings/llvm.gpg
echo "deb [signed-by=/usr/share/keyrings/llvm.gpg] https://apt.llvm.org/$VERSION_CODENAME/ llvm-toolchain-$VERSION_CODENAME-$LLVM main" > /etc/apt/sources.list.d/llvm.list
apt-get update
apt-get install -y --no-install-recommends \
  "clang-$LLVM" "lld-$LLVM" "llvm-$LLVM" libc6-dev git unzip file patchelf pkg-config desktop-file-utils \
  libwayland-dev libxcb1-dev libxcb-randr0-dev libxkbcommon-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev libdbus-1-dev \
  libvulkan1 mesa-vulkan-drivers fonts-dejavu-core python3-pip
for tool in clang clang++ ld.lld lld llvm-ar llvm-profdata; do
  ln -sf "/usr/lib/llvm-$LLVM/bin/$tool" "/usr/local/bin/$tool"
done

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
curl -fsSL --retry 8 --retry-all-errors -o "$tmp/wgpu.zip" "https://github.com/gfx-rs/wgpu-native/releases/download/$WGPU/wgpu-linux-x86_64-release.zip"
echo "$WGPU_SHA  $tmp/wgpu.zip" | sha256sum -c -
unzip -q "$tmp/wgpu.zip" -d "$tmp/wgpu"
mkdir -p /usr/local/include /usr/local/lib
cp -r "$tmp/wgpu/include/webgpu" /usr/local/include/
install -m 755 "$tmp/wgpu/lib/libwgpu_native.so" /usr/local/lib/
ldconfig
