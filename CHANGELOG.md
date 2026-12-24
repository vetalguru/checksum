# Changelog

## 1.0.0

The first numbered version. Names and calls of the library are the same as before.

### Fixed

- A read error, or a directory in place of a file, gave the CRC of what was read before it, usually 0. Now it throws.
- A buffer size of 0 made `calculate_file()` run forever. Now it throws `std::invalid_argument`.
- An incremental calculator used the table of the calculator that created it, even after that one was gone.
- The header did not include `<stdexcept>`.
- The CMake project did not work inside another project.

### Added

- `calculate_stream()` for an open `FILE*`.
- `const` calculators.
- The CMake target `checksum::crc`, installation and a package for `find_package()`.
- The program prints the CRC of files or of the standard input. It was a demonstration before, see `example/` for one.
- README, MIT license, linters, more tests, and CI on Linux, macOS, Windows and a big-endian machine.

### Changed

- The header no longer includes `<fstream>`.
- Errors of files are `std::system_error`, a kind of `std::runtime_error`, and say what the system said.
- The documentation warns about padding in `calculate_struct()`.
