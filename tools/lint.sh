#!/usr/bin/env bash
# Runs every linter over the sources. Any finding is an error.
#
# Usage: tools/lint.sh <build directory with compile_commands.json, configured with clang>
set -euo pipefail
cd "$(dirname "$0")/.."
build="$1"

# The example is a project of its own and is not in compile_commands.json.
mapfile -t all < <(git ls-files '*.cpp' '*.hpp')
mapfile -t sources < <(git ls-files 'app/*.cpp' 'tests/*.cpp')

echo "clang-format"
clang-format-18 --dry-run -Werror "${all[@]}"

# unusedStructMember: cppcheck does not see that the typed tests use the members.
echo "cppcheck"
cppcheck --enable=warning,style,performance,portability --std=c++17 --library=googletest --inline-suppr \
    --suppress=missingIncludeSystem --suppress=useStlAlgorithm --suppress='unusedStructMember:tests/*' \
    --error-exitcode=1 --quiet \
    -DCHECKSUM_VERSION='""' -DCHECKSUM_TEST_DATA='""' -I lib/include -I app app example tests

echo "clang-tidy"
printf '%s\n' "${sources[@]}" | xargs -P "$(nproc)" -n 1 clang-tidy-18 --quiet -p "$build"

echo "gofmt"
test -z "$(gofmt -l tests)"

echo "shellcheck"
git ls-files '*.sh' | xargs shellcheck

echo "yamllint"
yamllint --strict .
