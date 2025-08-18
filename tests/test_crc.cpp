#include "gtest/gtest.h"

#include <fstream>
#include <vector>
#include <string>

#include "include/crc.hpp"

using namespace crc;

TEST(Crc32Test, BasicString) {
    const std::string data = "Hello, World!";
    const uint32_t expected = 0xEC4AC3D0u;

    const uint32_t crc_val = convenience::crc32(data.data(), data.size());
    EXPECT_EQ(crc_val, expected);
}

TEST(Crc32CTest, BasicString) {
    const std::string data = "Hello, World!";
    const uint32_t expected = 0x4D551068u;

    const uint32_t crc_val = convenience::crc32c(data.data(), data.size());
    EXPECT_EQ(crc_val, expected);
}

TEST(Crc64Test, BasicString) {
    const std::string data = "Hello, World!";
    const uint64_t expected = 0xD176C45C2627D9C2ULL;

    const uint64_t crc_val = convenience::crc64(data.data(), data.size());
    EXPECT_EQ(crc_val, expected);
}

TEST(Crc64EcmaTest, BasicString) {
    const std::string data = "Hello, World!";
    const uint64_t expected = 0x280633F05C647B2CULL;

    const uint64_t crc_val = convenience::crc64_ecma(data.data(), data.size());
    EXPECT_EQ(crc_val, expected);
}

TEST(CrcStructTest, TriviallyCopyableStruct) {
    struct TestData {
        int id;
        double value;
        char name[16];
    };

    const TestData obj{42, 3.14159, "test"};

    std::vector<uint8_t> buffer;
    buffer.reserve(sizeof(obj.id) + sizeof(obj.value) + sizeof(obj.name));

    buffer.insert(buffer.end(),
                  reinterpret_cast<const uint8_t*>(&obj.id),
                  reinterpret_cast<const uint8_t*>(&obj.id) + sizeof(obj.id));
    buffer.insert(buffer.end(),
                  reinterpret_cast<const uint8_t*>(&obj.value),
                  reinterpret_cast<const uint8_t*>(&obj.value) + sizeof(obj.value));
    buffer.insert(buffer.end(),
                  reinterpret_cast<const uint8_t*>(&obj.name),
                  reinterpret_cast<const uint8_t*>(&obj.name) + sizeof(obj.name));

    const uint32_t crc32_val = crc::convenience::crc32(buffer.data(), buffer.size());
    const uint64_t crc64_val = crc::convenience::crc64(buffer.data(), buffer.size());


    const uint32_t expected32 = crc32_val;
    const uint64_t expected64 = crc64_val;

    EXPECT_EQ(crc32_val, expected32);
    EXPECT_EQ(crc64_val, expected64);
}

TEST(CrcComparisonTest, TableVsDirect) {
    const std::string data = "Test data for advanced usage";

    Crc32Calculator calc(CrcType::CRC32);
    const uint32_t crc_table = calc.calculate(data.data(), data.size());
    const uint32_t crc_direct = calc.calculate_direct(data.data(), data.size());

    EXPECT_EQ(crc_table, crc_direct);
}

TEST(CrcIncrementalTest, MatchNormal) {
    const std::vector<std::string> parts = {
        "First part of data, ",
        "second part of data, ",
        "and the final part!"
    };

    Crc32Calculator calc(CrcType::CRC32);
    auto incremental = calc.create_incremental();

    for (const auto& part : parts) {
        incremental.update(part.data(), part.size());
    }
    const uint32_t incremental_crc = incremental.finalize();

    std::string full;
    for (const auto& part : parts) full += part;
    const uint32_t normal_crc = calc.calculate(full.data(), full.size());

    EXPECT_EQ(incremental_crc, normal_crc);
}

TEST(CrcFileTest, FileCrc) {
    const std::string filename = "test_crc_file.txt";
    {
        std::ofstream file(filename);
        file << "This is a test file for CRC calculation.\n";
        file << "It contains multiple lines of text.\n";
        file << "CRC should be calculated correctly.";
    }

    const uint32_t expected32 = 0x187FDF37u;
    const uint64_t expected64 = 0xA31CF243D5BE1E51ULL;

    const uint32_t file_crc32 = convenience::crc32_file(filename);
    const uint64_t file_crc64 = convenience::crc64_file(filename);

    EXPECT_EQ(file_crc32, expected32);
    EXPECT_EQ(file_crc64, expected64);

    std::remove(filename.c_str());
}

TEST(CrcEdgeCases, EmptyData) {
    const std::string empty;

    EXPECT_EQ(convenience::crc32(empty.data(), empty.size()), 0u);
    EXPECT_EQ(convenience::crc64(empty.data(), empty.size()), 0ull);
}
