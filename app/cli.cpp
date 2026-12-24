#include "cli.hpp"

#include <array>
#include <cstddef>
#include <iomanip>
#include <ios>
#include <sstream>
#include <stdexcept>
#include <string_view>

#include <crc.hpp>

namespace cli {
namespace {

constexpr std::string_view USAGE =
    "Usage: checksum [-a ALGORITHM] [FILE]...\n"
    "Print the CRC of each FILE. Without a FILE, or when it is -, read the standard input.\n"
    "\n"
    "  -a, --algorithm ALGORITHM  one of:\n"
    "        crc32       zip, gzip, PNG, Ethernet (the default)\n"
    "        crc32c      iSCSI, ext4, Btrfs\n"
    "        crc64-iso   hash/crc64 of Go with its ISO table\n"
    "        crc64-ecma  xz\n"
    "  -h, --help                 print this help\n"
    "  -V, --version              print the version\n"
    "\n"
    "Exit status: 0 on success, 1 if a file could not be read, 2 on a wrong command line.\n";

struct Algorithm {
    std::string_view name;
    crc::CrcType type;
    bool is_64_bit;
};

constexpr std::array<Algorithm, 4> ALGORITHMS = {{
    {"crc32", crc::CrcType::CRC32, false},
    {"crc32c", crc::CrcType::CRC32C, false},
    {"crc64-iso", crc::CrcType::CRC64_ISO, true},
    {"crc64-ecma", crc::CrcType::CRC64_ECMA, true},
}};

struct Options {
    Algorithm algorithm = ALGORITHMS.front();
    std::vector<std::string> files;
    bool help = false;
    bool version = false;
};

Algorithm find_algorithm(const std::string& name) {
    for (const Algorithm& algorithm : ALGORITHMS) {
        if (algorithm.name == name) {
            return algorithm;
        }
    }
    throw std::invalid_argument("unknown algorithm: " + name);
}

Options parse(const std::vector<std::string>& args) {
    Options options;
    bool only_files = false; // after --
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (only_files || arg == "-" || arg.empty() || arg.front() != '-') {
            options.files.push_back(arg);
        } else if (arg == "--") {
            only_files = true;
        } else if (arg == "-h" || arg == "--help") {
            options.help = true;
        } else if (arg == "-V" || arg == "--version") {
            options.version = true;
        } else if (arg == "-a" || arg == "--algorithm") {
            if (++i == args.size()) {
                throw std::invalid_argument(arg + " needs the name of an algorithm");
            }
            options.algorithm = find_algorithm(args[i]);
        } else {
            throw std::invalid_argument("unknown option: " + arg);
        }
    }
    if (options.files.empty()) {
        options.files.emplace_back("-");
    }
    return options;
}

template<typename Calculator>
std::string checksum(const Calculator& calculator, const std::string& file, std::FILE* input) {
    const auto value = file == "-" ? calculator.calculate_stream(input) : calculator.calculate_file(file);
    std::ostringstream text;
    text << std::hex << std::setfill('0') << std::setw(static_cast<int>(sizeof(value) * 2)) << value;
    return text.str();
}

std::string checksum(const Algorithm& algorithm, const std::string& file, std::FILE* input) {
    return algorithm.is_64_bit ? checksum(crc::Crc64Calculator(algorithm.type), file, input)
                               : checksum(crc::Crc32Calculator(algorithm.type), file, input);
}

} // namespace

int run(const std::vector<std::string>& args, std::FILE* input, std::ostream& output, std::ostream& errors) {
    Options options;
    try {
        options = parse(args);
    } catch (const std::invalid_argument& error) {
        errors << "checksum: " << error.what() << "\nTry 'checksum --help'.\n";
        return USAGE_ERROR;
    }

    int exit_code = SUCCESS;
    if (options.help) {
        output << USAGE;
    } else if (options.version) {
        output << "checksum " << CHECKSUM_VERSION << '\n';
    } else {
        for (const std::string& file : options.files) {
            try {
                output << checksum(options.algorithm, file, input) << "  " << file << '\n';
            } catch (const std::runtime_error& error) {
                errors << "checksum: " << error.what() << '\n';
                exit_code = FILE_ERROR;
            }
        }
    }

    // A full disk must not look like success.
    if (!output.flush()) {
        errors << "checksum: cannot write the output\n";
        return FILE_ERROR;
    }
    return exit_code;
}

} // namespace cli
