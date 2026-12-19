#!/bin/bash

## build Scripal Linux packages
##
## usage: ship/ship.sh          (from any directory, do NOT use sudo)
## output: ship/<version>/  - deb for Ubuntu and Debian, rpm for Fedora,
##                            scripal-so-linux-x64.tar.xz for the npm package
## needs:  cmake, fpm (gem install fpm), rpmbuild (package rpm)

set -euo pipefail
umask 022

shipDir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
rootDir="$(dirname "$shipDir")"
cmakeDir="$rootDir/cmake-build"

if [ "$(id -u)" -eq 0 ]; then
  echo "do not run ship.sh with sudo, files would end up owned by root" >&2
  exit 1
fi
if ! fpm --version >/dev/null 2>&1; then
  echo "fpm does not run with the installed Ruby, reinstall it: sudo gem install fpm" >&2
  exit 1
fi
if ! command -v rpmbuild >/dev/null; then
  echo "rpmbuild is missing, install it: sudo apt install rpm" >&2
  exit 1
fi

version=$(grep -Po '(?<=\bVERSION  = ")\d+(\.\d+)*' "$rootDir/inc/definitions.hpp")
outDir="$shipDir/$version"
mkdir -p "$outDir"
echo "building Scripal $version into $outDir"

# build release versions, one target at a time:
# scripal/scripal_d and so_scripal/so_scripal_d write the same file and break parallel builds
cmake -S "$cmakeDir" -B "$cmakeDir" -D CMAKE_BUILD_TYPE=Release
for target in scripal a_scripal so_scripal; do
  cmake --build "$cmakeDir" --target "$target"
done

# stage the package tree in a temporary directory
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
root="$stage/root"
lib="$root/usr/lib/scripal"
mkdir -p "$root/usr/bin" "$lib" "$root/usr/include/scripal"

cp "$cmakeDir/libscripal.a" "$cmakeDir/libscripal.so" "$lib"
cp "$rootDir/scripal" "$root/usr/bin"
cp "$rootDir"/inc/* "$root/usr/include/scripal"
# only files tracked by git, no test output, node_modules, obj or __pycache__
(cd "$rootDir" && git ls-files -z -- wrapper test | xargs -0 cp --parents -t "$lib")
chmod -R go-w "$root"
chmod -R ugo+rw "$lib/wrapper"

parms=(-s dir -a x86_64 -n scripal -v "$version" --license BSL -m scripal@test.de
       --description "generic processor to search, match and manipulate text or text files"
       --depends pandoc --depends poppler-utils --force -C "$root")
debParms=(-t deb --deb-user root --deb-group root)

# Ubuntu and Debian
fpm "${parms[@]}" "${debParms[@]}" -p "$outDir/scripal.ubuntu_${version}_amd64.deb" .
fpm "${parms[@]}" "${debParms[@]}" -p "$outDir/scripal.debian_${version}_amd64.deb" .

# Fedora/RedHat use /usr/lib64
mv "$root/usr/lib" "$root/usr/lib64"
fpm "${parms[@]}" -t rpm --rpm-user root --rpm-group root --rpm-auto-add-directories --rpm-use-file-permissions \
  -p "$outDir/scripal.fedora.${version}.x84_64.rpm" .

# library archive the npm package downloads from the GitHub release
tar -cJf "$outDir/scripal-so-linux-x64.tar.xz" --owner=0 --group=0 -C "$cmakeDir" libscripal.so

echo "done:"
ls -l "$outDir"
