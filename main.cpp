#include <iostream>
#include <string>
#include <vector>
#include <fstream>

#include "include/crc.hpp"

void demonstrate_basic_usage() {
    std::cout << "=== Basic usage ===" << std::endl;

    const std::string test_data = "Hello, World!";

    // CRC32
    std::cout << "CRC32: 0x" << std::hex << std::uppercase
              << crc::convenience::crc32(test_data.data(), test_data.size()) << std::endl;

    // CRC32C (Castagnoli)
    std::cout << "CRC32C: 0x" << std::hex << std::uppercase
              << crc::convenience::crc32c(test_data.data(), test_data.size()) << std::endl;

    // CRC64
    std::cout << "CRC64: 0x" << std::hex << std::uppercase
              << crc::convenience::crc64(test_data.data(), test_data.size()) << std::endl;

    // CRC64 ECMA
    std::cout << "CRC64 ECMA: 0x" << std::hex << std::uppercase
              << crc::convenience::crc64_ecma(test_data.data(), test_data.size()) << std::endl;

    std::cout << std::dec << std::endl;
}

void demonstrate_struct_crc() {
    std::cout << "=== CRC for structs ===" << std::endl;

    struct TestData {
        int id;
        double value;
        char name[16];
    };

    const TestData data = {42, 3.14159, "test"};

    std::cout << "CRC32 of struct: 0x" << std::hex << std::uppercase
              << crc::convenience::crc32_struct(data) << std::endl;

    std::cout << "CRC64 of struct: 0x" << std::hex << std::uppercase
              << crc::convenience::crc64_struct(data) << std::endl;

    std::cout << std::dec << std::endl;
}

void demonstrate_advanced_usage32() {
    std::cout << "=== Advanced usage ===" << std::endl;

    // Create calculators
    crc::Crc32Calculator calc32(crc::CrcType::CRC32);
    const std::string data = "Test data for advanced usage";

    // Compare calculation methods
    const auto crc_table = calc32.calculate(data.data(), data.size());
    const auto crc_direct = calc32.calculate_direct(data.data(), data.size());

    std::cout << "CRC32 (table-driven): 0x" << std::hex << std::uppercase << crc_table << std::endl;
    std::cout << "CRC32 (direct calculation): 0x" << std::hex << std::uppercase << crc_direct << std::endl;
    std::cout << "Methods produce "
              << (crc_table == crc_direct ? "the same" : "different") << " result" << std::endl;

    std::cout << std::dec << std::endl;
}

void demonstrate_advanced_usage64() {
    std::cout << "=== Advanced usage ===" << std::endl;

    // Create calculators
    crc::Crc64Calculator calc64(crc::CrcType::CRC64_ISO);

    const std::string data = "Test data for advanced usage";

    // Compare calculation methods
    auto crc_table = calc64.calculate(data.data(), data.size());
    auto crc_direct = calc64.calculate_direct(data.data(), data.size());

    std::cout << "CRC64 (table-driven): 0x" << std::hex << std::uppercase << crc_table << std::endl;
    std::cout << "CRC64 (direct calculation): 0x" << std::hex << std::uppercase << crc_direct << std::endl;
    std::cout << "Methods produce "
              << (crc_table == crc_direct ? "the same" : "different") << " result" << std::endl;

    std::cout << std::dec << std::endl;
}

void demonstrate_incremental_crc() {
    std::cout << "=== Incremental CRC calculation ===" << std::endl;

    crc::Crc32Calculator calc(crc::CrcType::CRC32);
    auto incremental = calc.create_incremental();

    const std::vector<std::string> data_parts = {
        "First part of data, ",
        "second part of data, ",
        "and the final part!"
    };

    // Incremental calculation
    for (const auto& part : data_parts) {
        incremental.update(part.data(), part.size());
    }
    auto incremental_crc = incremental.finalize();

    // Normal calculation (all data at once)
    std::string all_data;
    for (const auto& part : data_parts) {
        all_data += part;
    }
    const auto normal_crc = calc.calculate(all_data.data(), all_data.size());

    std::cout << "Incremental CRC32: 0x" << std::hex << std::uppercase << incremental_crc << std::endl;
    std::cout << "Normal CRC32: 0x" << std::hex << std::uppercase << normal_crc << std::endl;
    std::cout << "Results "
              << (incremental_crc == normal_crc ? "match" : "do not match") << std::endl;

    std::cout << std::dec << std::endl;
}

void demonstrate_file_crc() {
    std::cout << "=== File CRC ===" << std::endl;

    // Create a test file
    const std::string filename = "test_file.txt";
    {
        std::ofstream file(filename);
        file << "This is a test file for CRC calculation.\n";
        file << "It contains multiple lines of text.\n";
        file << "CRC should be calculated correctly.";
    }

    try {
        const auto file_crc32 = crc::convenience::crc32_file(filename);
        const auto file_crc64 = crc::convenience::crc64_file(filename);

        std::cout << "CRC32 of file '" << filename << "': 0x"
                  << std::hex << std::uppercase << file_crc32 << std::endl;
        std::cout << "CRC64 of file '" << filename << "': 0x"
                  << std::hex << std::uppercase << file_crc64 << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Error while reading file: " << e.what() << std::endl;
    }

    std::cout << std::dec << std::endl;
}

void demonstrate_vector_crc() {
    std::cout << "=== CRC for vectors ===" << std::endl;

    const std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    const auto vector_crc32 = crc::convenience::crc32(numbers.data(), numbers.size() * sizeof(int));
    const auto vector_crc64 = crc::convenience::crc64(numbers.data(), numbers.size() * sizeof(int));

    std::cout << "CRC32 of vector: 0x" << std::hex << std::uppercase << vector_crc32 << std::endl;
    std::cout << "CRC64 of vector: 0x" << std::hex << std::uppercase << vector_crc64 << std::endl;

    std::cout << std::dec << std::endl;
}

int main() {
    try {
        demonstrate_basic_usage();
        demonstrate_struct_crc();
        demonstrate_advanced_usage32();
        demonstrate_advanced_usage64();
        demonstrate_incremental_crc();
        demonstrate_file_crc();
        demonstrate_vector_crc();

        std::cout << "All demonstrations completed successfully!" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
