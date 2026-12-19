#!/bin/sh
# checks build/assets.c (real or placeholder) against the game's own loader, no raylib needed
set -e
cd "$(dirname "$0")/../.."
gcc -std=gnu11 -g -fsanitize=address,undefined -Itools/test/mock -Isrc src/pack.c build/assets.c tools/test/check_assets.c -lm -o build/check_assets
build/check_assets | tail -3
