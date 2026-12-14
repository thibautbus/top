#!/usr/bin/env bash
# Writes a release's README.txt from .github/release-readme.txt: its version, its platform, and the licences its
# download carries, named from the files in the folder that holds them, so that the line says what each platform ships.
#
#   tools/release_readme.sh VERSION PLATFORM LICENCES_DIR OUT_FILE [WHERE]
#
# WHERE says where the licences are, "in the files that come with it" by default (the macOS application keeps them in
# its Contents/Resources).
set -euo pipefail

if [ $# -lt 4 ] || [ $# -gt 5 ]; then
    echo "usage: tools/release_readme.sh VERSION PLATFORM LICENCES_DIR OUT_FILE [WHERE]" >&2
    exit 2
fi
root="$(cd "$(dirname "$0")/.." && pwd)"
version="$1" platform="$2" dir="$3" out="$4" where="${5:-in the files that come with it}"

names=()
there() { compgen -G "$dir/$1" >/dev/null; }
there '*-OFL.txt' && names+=("the fonts")
there 'SameBoy-LICENSE.txt' && names+=("SameBoy")
there 'mGBA-LICENSE.txt' && names+=("mGBA (with its notice and its one patch)")
there 'xBR-LICENSE.txt' && names+=("the xBR filter")
there 'inih-LICENSE.txt' && names+=("inih")
there 'Lua-LICENSE.txt' && names+=("Lua")
there 'rcheevos-LICENSE.txt' && names+=("rcheevos")
there 'SDL3-LICENSE.txt' && names+=("SDL 3")
there 'libwinpthread-COPYING.txt' && names+=("libwinpthread")
there 'AppImage-runtime-LICENSE.txt' && names+=("the AppImage runtime (with libfuse, squashfuse, zstd, zlib, musl and mimalloc)")
if [ ${#names[@]} -eq 0 ]; then
    echo "no licence in $dir" >&2
    exit 1
fi

list="${names[0]}"
last=$((${#names[@]} - 1))
for ((i = 1; i < last; i++)); do list+=", ${names[i]}"; done
if [ "$last" -gt 0 ]; then list+=" and ${names[last]}"; fi

text="$(cat "$root/.github/release-readme.txt")"
for key in X.Y.Z PLATFORM LICENCES WHERE; do
    case "$text" in *"$key"*) ;; *) echo "$root/.github/release-readme.txt has no $key" >&2; exit 1 ;; esac
done
text="${text//X.Y.Z/$version}"
text="${text//PLATFORM/$platform}"
text="${text//LICENCES/$list}"
text="${text//WHERE/$where}"
printf '%s\n' "$text" > "$out"
