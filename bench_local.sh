#!/usr/bin/env bash
set -euo pipefail

make clean
make

./crawler "Tom Hanks" 2 > out_tom_hanks_depth2.txt 2> time_tom_hanks_depth2.txt

echo "Wrote out_tom_hanks_depth2.txt and time_tom_hanks_depth2.txt"
