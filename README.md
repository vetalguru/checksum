# checksum

CRC-32 and CRC-64 in one C++17 header without dependencies, and a small program that prints the CRC of files.

```cpp
#include <crc.hpp>

const std::string text = "123456789";
std::uint32_t crc = crc::convenience::crc32(text.data(), text.size()); // 0xcbf43926
```

| `CrcType` | Program | Used by | Also known as | CRC of `123456789` |
| --- | --- | --- | --- | --- |
| `CRC32` | `crc32` | zip, gzip, PNG, Ethernet | CRC-32/ISO-HDLC | `cbf43926` |
| `CRC32C` | `crc32c` | iSCSI, ext4, Btrfs | CRC-32/ISCSI, Castagnoli | `e3069283` |
| `CRC64_ISO` | `crc64-iso` | Go (`hash/crc64`, `ISO`) | CRC-64/GO-ISO | `b90956c775a41001` |
| `CRC64_ECMA` | `crc64-ecma` | xz, Go (`hash/crc64`, `ECMA`) | CRC-64/XZ | `995dc9bbdf1939fa` |

`CRC64_ECMA` is not CRC-64/ECMA-182: the polynomial is the same, the bit order is not.

A CRC finds accidental damage. It does not protect against someone who changes the data on purpose.

## Use it in a project

**With CMake, from GitHub:**

```cmake
include(FetchContent)
FetchContent_Declare(checksum
    GIT_REPOSITORY https://github.com/vetalguru/checksum
    GIT_TAG master) # better a tag or a commit, so that the library does not change by itself
FetchContent_MakeAvailable(checksum)

target_link_libraries(my_program PRIVATE checksum::crc)
```

A git submodule with `add_subdirectory()` works the same way. Your project gets the header only: no program, no tests, no
compiler options.

**With CMake, installed:**

```sh
cmake -S . -B build -DCHECKSUM_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix ~/.local
```

```cmake
find_package(checksum 1.0 REQUIRED) # with -DCMAKE_PREFIX_PATH=$HOME/.local
target_link_libraries(my_program PRIVATE checksum::crc)
```

**Without CMake:** copy [`crc.hpp`](lib/include/crc.hpp).

[`example/`](example) is a complete project of this kind.

Needs C++17: GCC 10, Clang, Apple Clang or Visual Studio 2022. CMake 3.16 or newer.

## Library

```cpp
// Short functions for the usual cases: crc32, crc32c, crc64 (ISO), crc64_ecma,
// crc32_file, crc64_file, crc32_struct, crc64_struct
std::uint32_t a = crc::convenience::crc32_file("image.png");

// A calculator for any of the algorithms. It can be used by several threads.
const crc::Crc64Calculator xz(crc::CrcType::CRC64_ECMA);
std::uint64_t b = xz.calculate(data, size);
std::uint64_t c = xz.calculate_file("archive.tar");
std::uint64_t d = xz.calculate_stream(stdin);

// Data that comes in parts
auto parts = xz.create_incremental();
parts.update(header, header_size);
parts.update(body, body_size);
std::uint64_t e = parts.finalize();
```

**Errors.** A file that can't be opened or read throws `std::system_error`, which is a `std::runtime_error`. An
algorithm of the wrong width throws `std::invalid_argument`. Calculations in memory don't throw.

**Structs.** `calculate_struct()` and `update_struct()` take the object as it lies in memory. If the compiler put padding
between the members, its bytes count too, and they can be anything: the same values may then give another CRC each time.
For such a type pass the members one by one to an incremental calculator, as the example does. The result also depends on
the byte order of the machine.

## Program

```console
$ checksum LICENSE tests/data/check.txt
704119a7  LICENSE
cbf43926  tests/data/check.txt
$ printf 123456789 | checksum -a crc64-ecma
995dc9bbdf1939fa  -
```

`checksum --help` lists the options. The exit status is 0 on success, 1 if a file could not be read, 2 on a wrong command
line.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The tests download GoogleTest. CI also runs:

| What | How |
| --- | --- |
| clang-format, clang-tidy, cppcheck, gofmt, shellcheck, yamllint | `tools/lint.sh <build directory configured with clang>` |
| Comparison with the Go standard library on random files | `tests/compare_with_go.sh <checksum program>` |
| Use from another project, in each of the ways above | `tools/check_package.sh` |
| AddressSanitizer, UndefinedBehaviorSanitizer, line coverage of 100 % | see [`ci.yml`](.github/workflows/ci.yml) |
| Linux, macOS, Windows and a big-endian machine (s390x) | see [`ci.yml`](.github/workflows/ci.yml) |

## License

[MIT](LICENSE)
