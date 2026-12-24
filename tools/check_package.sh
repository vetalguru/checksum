#!/usr/bin/env bash
# Uses the library from another project in each way that README.md describes. The example is that project.
#
# Usage: tools/check_package.sh   (CMAKE and CXX choose the programs)
set -euo pipefail
source_dir="$(realpath "$(dirname "$0")/..")"
cmake="${CMAKE:-cmake}"
work="$(mktemp -d)"
trap 'rm -r "$work"' EXIT
cd "$work"

quiet() {
    "$@" >log 2>&1 || { cat log; return 1; }
}

echo "1. Installed, with find_package()"
quiet "$cmake" -S "$source_dir" -B library -DCHECKSUM_BUILD_TESTS=OFF
quiet "$cmake" --build library
quiet "$cmake" --install library --prefix "$work/prefix"
quiet "$cmake" -S "$source_dir/example" -B installed -DCMAKE_PREFIX_PATH="$work/prefix"
quiet "$cmake" --build installed
grep -q "^checksum_DIR:PATH=$work/prefix/" installed/CMakeCache.txt # the package was found, not downloaded
installed/example "$source_dir/tests/data/check.txt" | tee installed.txt

echo "2. From the sources, with FetchContent"
quiet "$cmake" -S "$source_dir/example" -B fetched -DCMAKE_DISABLE_FIND_PACKAGE_checksum=ON \
    -DFETCHCONTENT_SOURCE_DIR_CHECKSUM="$source_dir"
quiet "$cmake" --build fetched
fetched/example "$source_dir/tests/data/check.txt" | diff installed.txt -
# Nothing but the library may get into the other project.
quiet "$cmake" --install fetched --prefix "$work/foreign"
test ! -e "$work/foreign"
test -z "$(find fetched -name 'checksum' -type f -o -name '*gtest*')"

echo "3. The header alone"
mkdir alone
cp "$source_dir/lib/include/crc.hpp" "$source_dir/example/main.cpp" alone
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -Ialone alone/main.cpp -o alone/example
alone/example "$source_dir/tests/data/check.txt" | diff installed.txt -

echo "4. The installed program"
test "$(printf 123456789 | "$work/prefix/bin/checksum" -a crc64-ecma)" = "995dc9bbdf1939fa  -"
