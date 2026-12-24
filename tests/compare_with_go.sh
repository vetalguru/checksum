#!/usr/bin/env bash
# Compares the program with the Go standard library, which has all four algorithms, on files of random data.
#
# Usage: tests/compare_with_go.sh <the checksum program>
set -euo pipefail
program="$(realpath "$1")"
reference="$(realpath "$(dirname "$0")")/reference/main.go"
directory="$(mktemp -d)"
trap 'rm -r "$directory"' EXIT
cd "$directory"

for size in 0 1 2 3 7 8 9 255 256 1000 4096 8191 8192 8193 65537 1000000 20000000; do
    head -c "$size" /dev/urandom >"random-$size"
done

go run "$reference" random-* >expected.txt
for file in random-*; do
    for algorithm in crc32 crc32c crc64-iso crc64-ecma; do
        "$program" -a "$algorithm" "$file" >>by-name.txt
        "$program" -a "$algorithm" <"$file" | sed "s/-\$/$file/" >>standard-input.txt
    done
done

diff expected.txt by-name.txt
diff expected.txt standard-input.txt
echo "the same for $(wc -l <expected.txt) checksums"
