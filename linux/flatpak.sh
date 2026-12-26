#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
arch=${ARCH:-$(uname -m | sed s/arm64/aarch64/)}
case $arch in x86_64) platform=linux/amd64 vol=bs-flatpak-x86_64 ;; aarch64) platform=linux/arm64 vol=bs-flatpak ;; *) echo "mimari: $arch" >&2; exit 1 ;; esac
mkdir -p "$here/build/out"
docker run --rm --privileged --platform $platform -v $vol:/var/lib/flatpak -v "$root":/repo debian:trixie-slim sh -c '
set -e
apt-get update -qq >/dev/null
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq flatpak flatpak-builder appstream desktop-file-utils ca-certificates >/dev/null 2>&1
flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak install -y --noninteractive flathub org.gnome.Platform//51 org.gnome.Sdk//51 org.flatpak.Builder >/dev/null
cd /repo/linux
appstreamcli validate --no-net com.baresudoku.BareSudoku.metainfo.xml
desktop-file-validate com.baresudoku.BareSudoku.desktop
flatpak-builder --force-clean --disable-rofiles-fuse --state-dir=build/flatpak-builder --repo=build/repo-'$arch' build/app-'$arch' com.baresudoku.BareSudoku.yml >/dev/null
flatpak run --command=flatpak-builder-lint org.flatpak.Builder manifest com.baresudoku.BareSudoku.yml
flatpak run --command=flatpak-builder-lint org.flatpak.Builder repo build/repo-'$arch' || true
flatpak build-bundle build/repo-'$arch' build/out/baresudoku-'$arch'.flatpak com.baresudoku.BareSudoku
'
ls -la "$here/build/out/baresudoku-$arch.flatpak"
