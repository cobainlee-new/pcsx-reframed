#!/usr/bin/env bash
# Changed for pcsx-reframed by Cobain Lee, 2026-12-28: the name, the version, the licence in the package (CHANGES.md)
# The emulator as one package per platform, from the build directories' dist/ folders, for a release:
#
#   dist/packages/pcsx-reframed-<version>-psc.tar.gz         build_psc/dist    Autobleem/bin/emunxt/ on the stick
#   dist/packages/pcsx-reframed-<version>-rpi-armhf.tar.gz   build_rpi/dist    Autobleem/bin/emunxt/ on a 32-bit Pi
#   dist/packages/pcsx-reframed-<version>-rpi-arm64.tar.gz   build_rpi64/dist  ... on a 64-bit Pi
#   dist/packages/pcsx-reframed-<version>-pcusb.tar.gz       build_pcusb/dist   AutoBleem's 32-bit PC USB stick
#   dist/packages/pcsx-reframed-<version>-win64.zip          build_win_rel (or build_win)  the exe, its DLLs, the plugins, the skin
#   dist/packages/pcsx-reframed-<version>.json               what is in them: version, commit, date, sha256 per file
#
# Each Linux tarball unpacks to pcsx-ab + plugins/*.so - the layout AutoBleem's launch scripts expect - and
# replaces the same files in Autobleem/bin/emunxt/, with the licence beside them. A target whose dist/ is missing is skipped with a note.
# The version is AB_FORK_VERSION (frontend/ab/ab_fork.h).
#
#   tools/make_packages.sh              -> dist/packages/
#   tools/make_packages.sh --version X  a version string of your own
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION=""
while [ $# -gt 0 ]; do
    case "$1" in
        --version) VERSION="$2"; shift 2 ;;
        *) echo "usage: $0 [--version X]" >&2; exit 2 ;;
    esac
done
[ -n "$VERSION" ] || VERSION="$(sed -n 's/^#define AB_FORK_VERSION "\(.*\)"/\1/p' frontend/ab/ab_fork.h)"
COMMIT="$(git rev-parse --short HEAD 2>/dev/null || echo unknown)"
DATE="$(date -u +%Y-%m-%d)"
OUT=dist/packages
rm -rf "$OUT"
mkdir -p "$OUT"

files=()
pack_linux() { # pack_linux <dist dir> <platform>
    local dist="$1" plat="$2" name="pcsx-reframed-$VERSION-$2.tar.gz"
    if [ ! -f "$dist/pcsx-ab" ]; then
        echo "  $plat: no $dist/pcsx-ab, skipped" >&2
        return
    fi
    local extra=()
    [ -d "$dist/skin" ] && extra+=(skin)
    [ -d "$dist/lang" ] && extra+=(lang)
    # what the launcher may hand over (frontend/ab/ab_config.h) - without it the launcher uses none of it
    [ -f "$dist/abfeatures" ] && extra+=(abfeatures)
    tar -C "$dist" --owner=0 --group=0 --mode='u=rwX,go=rX' -czf "$OUT/$name" pcsx-ab plugins "${extra[@]}" -C "$PWD" COPYING
    files+=("$plat:$name")
    echo "  $plat: $name ($(du -h "$OUT/$name" | cut -f1))"
}
pack_windows() {
    # build_win_rel when there is one (a Release build), else the development build_win
    local name="pcsx-reframed-$VERSION-win64.zip" stage src=build_win
    [ -f build_win_rel/pcsx-ab.exe ] && src=build_win_rel
    if [ ! -f "$src/pcsx-ab.exe" ]; then
        echo "  win64: no $src/pcsx-ab.exe, skipped" >&2
        return
    fi
    stage="$(mktemp -d)"
    mkdir -p "$stage/pcsx-reframed/plugins" "$stage/pcsx-reframed/skin" "$stage/pcsx-reframed/lang"
    cp "$src/pcsx-ab.exe" "$src"/*.dll "$stage/pcsx-reframed/"
    cp "$src"/plugins/*.dll "$stage/pcsx-reframed/plugins/"
    cp frontend/pandora/skin/* frontend/ab/skin/* "$stage/pcsx-reframed/skin/"
    cp frontend/ab/lang/*.txt "$stage/pcsx-reframed/lang/"
    cp frontend/ab/abfeatures COPYING "$stage/pcsx-reframed/"
    # python's zipfile: MSYS2 has no zip, the Docker image no 7z
    python3 -c "import shutil, sys; shutil.make_archive(sys.argv[1], 'zip', sys.argv[2], 'pcsx-reframed')" "$OUT/${name%.zip}" "$stage"
    rm -rf "$stage"
    files+=("win64:$name")
    echo "  win64: $name ($(du -h "$OUT/$name" | cut -f1))"
}

echo "pcsx-reframed $VERSION ($COMMIT, $DATE):"
pack_linux build_psc/dist psc
pack_linux build_rpi/dist rpi-armhf
pack_linux build_rpi64/dist rpi-arm64
pack_linux build_pcusb/dist pcusb
pack_windows

# the manifest
{
    printf '{\n  "name": "pcsx-reframed",\n  "version": "%s",\n  "commit": "%s",\n  "date": "%s",\n' "$VERSION" "$COMMIT" "$DATE"
    printf '  "note": "a fork of pcsx-abnxt, for AutoBleem 2",\n'
    printf '  "files": {\n'
    first=1
    for f in "${files[@]}"; do
        plat="${f%%:*}"; name="${f#*:}"
        sha="$(sha256sum "$OUT/$name" | cut -d' ' -f1)"
        size="$(stat -c %s "$OUT/$name")"
        [ $first -eq 1 ] || printf ',\n'
        first=0
        printf '    "%s": {"file": "%s", "size": %s, "sha256": "%s"}' "$plat" "$name" "$size" "$sha"
    done
    printf '\n  }\n}\n'
} > "$OUT/pcsx-reframed-$VERSION.json"
echo "  manifest: pcsx-reframed-$VERSION.json"
ls -l "$OUT"
