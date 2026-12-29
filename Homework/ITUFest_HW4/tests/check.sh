#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for ad in idle fest; do
    ./fest < "tests/$ad.fest" > "$d/schedule.c"
    cc -std=c11 -Wall -Wextra -pedantic "$d/schedule.c" -o "$d/schedule"
    "$d/schedule" > "$d/output"
    diff -u "tests/$ad.txt" "$d/output"
    echo "$ad passed"
done
durum=0
./fest < tests/unknown.fest > "$d/kod" 2> "$d/unknown" || durum=$?
test "$durum" = 1 && test ! -s "$d/kod" || exit 1
printf 'Unknown stage: h\n' | diff -u - "$d/unknown"
echo "unknown test passed"
