#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "cli.hpp"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Otherwise Windows changes line ends and stops at Ctrl+Z.
    static_cast<void>(_setmode(_fileno(stdin), _O_BINARY));
#endif
    // argc can be 0.
    const std::vector<std::string> args(argv + (argc > 0 ? 1 : 0), argv + argc);
    return cli::run(args, stdin, std::cout, std::cerr);
}
