#ifndef CHECKSUM_CLI_HPP
#define CHECKSUM_CLI_HPP

#include <cstdio>
#include <ostream>
#include <string>
#include <vector>

namespace cli {

enum ExitCode { SUCCESS = 0, FILE_ERROR = 1, USAGE_ERROR = 2 };

// The whole program apart from main(): the arguments come without the program name, input stands for stdin.
int run(const std::vector<std::string>& args, std::FILE* input, std::ostream& output, std::ostream& errors);

} // namespace cli

#endif // CHECKSUM_CLI_HPP
