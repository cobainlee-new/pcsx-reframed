#!/bin/bash
# tools/test/pad_hotplug.sh [another in_sdl2gc.c] - builds and runs test_pad_hotplug.c on this machine
cd "$(dirname "$0")/../.." || exit 1
D=$(mktemp -d)
cp "${1:-frontend/libpicofe/in_sdl2gc.c}" $D/in_sdl2gc.c
gcc -g -O1 ${SAN--fsanitize=address} -Wall -Ifrontend/libpicofe $(sdl2-config --cflags) -o $D/t tools/test/test_pad_hotplug.c \
	$D/in_sdl2gc.c frontend/libpicofe/input.c $(sdl2-config --libs) || exit 1
# fixed addresses: with this kernel's random ones ASAN itself now and then crashes before main() (docker: --security-opt seccomp=unconfined)
SDL_VIDEODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 setarch -R $D/t | grep -v "^sdl2gc:"
exit ${PIPESTATUS[0]}
