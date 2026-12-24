// First, so that it can't lean on what other headers include.
#include <crc.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

using namespace crc;

namespace {

using Bytes = std::vector<uint8_t>;

template<typename T>
T reflect(T value) {
    T result = 0;
    for (std::size_t bit = 0; bit < sizeof(T) * 8; ++bit) {
        result = static_cast<T>(static_cast<T>(result << 1U) | static_cast<T>(value & 1U));
        value = static_cast<T>(value >> 1U);
    }
    return result;
}

// A second implementation, straight from the definition in the catalogue (refin, refout, init and xorout of all ones):
// the register is not reflected, only the bytes and the result are, and the polynomial is in its normal form.
template<typename T>
T reference(T polynomial, const uint8_t* data, std::size_t length) {
    constexpr std::size_t width = sizeof(T) * 8;
    T crc = static_cast<T>(~T{0});
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= static_cast<T>(static_cast<T>(reflect(data[i])) << (width - 8));
        for (int bit = 0; bit < 8; ++bit) {
            const bool top = (crc >> (width - 1)) != 0;
            crc = static_cast<T>(crc << 1U);
            if (top) {
                crc ^= polynomial;
            }
        }
    }
    return static_cast<T>(~reflect(crc));
}

struct Crc32 {
    static constexpr const char* NAME = "Crc32";
    using Calculator = Crc32Calculator;
    static constexpr CrcType TYPE = CrcType::CRC32;
    static constexpr uint32_t POLYNOMIAL = CrcPolynoms<uint32_t>::CRC32;
    static constexpr uint32_t REVERSED = CrcPolynoms<uint32_t>::CRC32_REVERSED;
    static constexpr uint32_t CHECK = 0xCBF43926U;
};

struct Crc32c {
    static constexpr const char* NAME = "Crc32c";
    using Calculator = Crc32Calculator;
    static constexpr CrcType TYPE = CrcType::CRC32C;
    static constexpr uint32_t POLYNOMIAL = CrcPolynoms<uint32_t>::CRC32C;
    static constexpr uint32_t REVERSED = CrcPolynoms<uint32_t>::CRC32C_REVERSED;
    static constexpr uint32_t CHECK = 0xE3069283U;
};

struct Crc64Iso {
    static constexpr const char* NAME = "Crc64Iso";
    using Calculator = Crc64Calculator;
    static constexpr CrcType TYPE = CrcType::CRC64_ISO;
    static constexpr uint64_t POLYNOMIAL = CrcPolynoms<uint64_t>::CRC64_ISO;
    static constexpr uint64_t REVERSED = CrcPolynoms<uint64_t>::CRC64_ISO_REVERSED;
    static constexpr uint64_t CHECK = 0xB90956C775A41001ULL;
};

struct Crc64Ecma {
    static constexpr const char* NAME = "Crc64Ecma";
    using Calculator = Crc64Calculator;
    static constexpr CrcType TYPE = CrcType::CRC64_ECMA;
    static constexpr uint64_t POLYNOMIAL = CrcPolynoms<uint64_t>::CRC64_ECMA;
    static constexpr uint64_t REVERSED = CrcPolynoms<uint64_t>::CRC64_ECMA_REVERSED;
    static constexpr uint64_t CHECK = 0x995DC9BBDF1939FAULL;
};

const std::string CHECK_INPUT = "123456789"; // of the catalogue

Bytes random_bytes(std::size_t length) {
    static std::mt19937 generator(20251224); // NOLINT(cert-msc32-c,cert-msc51-cpp): the same data in every run
    Bytes bytes(length);
    std::generate(bytes.begin(), bytes.end(), [] { return static_cast<uint8_t>(generator() & 0xFFU); });
    return bytes;
}

// A file that is there as long as the object. Tests run in parallel, so its name has the name of the test.
class TemporaryFile {
public:
    explicit TemporaryFile(const Bytes& content) {
        const testing::TestInfo& test = *testing::UnitTest::GetInstance()->current_test_info();
        std::string name = std::string("checksum_") + test.test_suite_name() + "_" + test.name();
        std::replace(name.begin(), name.end(), '/', '_');
        path_ = std::filesystem::temp_directory_path() / name;
        std::ofstream file(path_, std::ios::binary);
        for (const uint8_t byte : content) {
            file.put(static_cast<char>(byte));
        }
    }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;
    TemporaryFile(TemporaryFile&&) = delete;
    TemporaryFile& operator=(TemporaryFile&&) = delete;
    ~TemporaryFile() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }

    [[nodiscard]] std::string path() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

} // namespace

// Every algorithm

template<typename Algorithm>
class CrcTest : public testing::Test {
protected:
    using Calculator = typename Algorithm::Calculator;
    const Calculator calc{Algorithm::TYPE};
};

using Algorithms = testing::Types<Crc32, Crc32c, Crc64Iso, Crc64Ecma>;
struct AlgorithmName {
    template<typename Algorithm>
    static std::string GetName(int /*index*/) { // NOLINT(readability-identifier-naming): GoogleTest calls it
        return Algorithm::NAME;
    }
};
TYPED_TEST_SUITE(CrcTest, Algorithms, AlgorithmName);

TYPED_TEST(CrcTest, CheckValueOfTheCatalogue) {
    EXPECT_EQ(this->calc.calculate(CHECK_INPUT.data(), CHECK_INPUT.size()), TypeParam::CHECK);
    EXPECT_EQ(this->calc.calculate_direct(CHECK_INPUT.data(), CHECK_INPUT.size()), TypeParam::CHECK);
}

TYPED_TEST(CrcTest, PolynomialsAreReflections) {
    EXPECT_EQ(reflect(TypeParam::POLYNOMIAL), TypeParam::REVERSED);
}

TYPED_TEST(CrcTest, EmptyData) {
    EXPECT_EQ(this->calc.calculate("", 0), 0U);
    EXPECT_EQ(this->calc.calculate(nullptr, 0), 0U);
    EXPECT_EQ(this->calc.calculate_direct(nullptr, 0), 0U);
    EXPECT_EQ(this->calc.create_incremental().finalize(), 0U);
}

TYPED_TEST(CrcTest, RandomDataMatchesTheReference) {
    for (std::size_t length = 0; length < 300; ++length) {
        const Bytes data = random_bytes(length);
        const auto expected = reference(TypeParam::POLYNOMIAL, data.data(), data.size());
        ASSERT_EQ(this->calc.calculate(data.data(), data.size()), expected) << length;
        ASSERT_EQ(this->calc.calculate_direct(data.data(), data.size()), expected) << length;
    }
}

TYPED_TEST(CrcTest, PartsGiveTheSameAsTheWhole) {
    const Bytes data = random_bytes(200);
    const auto expected = this->calc.calculate(data.data(), data.size());
    auto incremental = this->calc.create_incremental();
    for (std::size_t split = 0; split <= data.size(); ++split) {
        incremental.update(data.data(), split);
        incremental.update(data.data() + split, data.size() - split);
        ASSERT_EQ(incremental.finalize(), expected) << split;
        incremental.reset();
    }
    EXPECT_EQ(incremental.finalize(), 0U);
}

TYPED_TEST(CrcTest, FinalizeDoesNotEndTheCalculation) {
    auto incremental = this->calc.create_incremental();
    incremental.update("1234", 4);
    EXPECT_EQ(incremental.finalize(), this->calc.calculate("1234", 4));
    incremental.update("56789", 5);
    EXPECT_EQ(incremental.finalize(), TypeParam::CHECK);
}

TYPED_TEST(CrcTest, IncrementalOutlivesItsCalculator) {
    auto calculator = std::make_unique<typename TypeParam::Calculator>(TypeParam::TYPE);
    auto incremental = calculator->create_incremental();
    calculator.reset();
    incremental.update(CHECK_INPUT.data(), CHECK_INPUT.size());
    EXPECT_EQ(incremental.finalize(), TypeParam::CHECK);
}

TYPED_TEST(CrcTest, StructIsItsBytes) {
    struct Packed {
        std::array<uint8_t, 9> bytes;
    };
    static_assert(std::has_unique_object_representations_v<Packed>);
    const Packed packed{{{'1', '2', '3', '4', '5', '6', '7', '8', '9'}}};
    EXPECT_EQ(this->calc.calculate_struct(packed), TypeParam::CHECK);

    auto incremental = this->calc.create_incremental();
    incremental.update_struct(packed);
    EXPECT_EQ(incremental.finalize(), TypeParam::CHECK);
}

TYPED_TEST(CrcTest, FileOfAnySize) {
    // Around the size of the buffer: this is where a reading loop goes wrong.
    for (const std::size_t size : {0U, 1U, 8191U, 8192U, 8193U, 16384U, 100000U}) {
        const Bytes data = random_bytes(size);
        const TemporaryFile file(data);
        const auto expected = this->calc.calculate(data.data(), data.size());
        EXPECT_EQ(this->calc.calculate_file(file.path()), expected) << size;
        EXPECT_EQ(this->calc.calculate_file(file.path(), 7), expected) << size;
    }
}

TYPED_TEST(CrcTest, StreamFromItsPosition) {
    const std::unique_ptr<std::FILE, int (*)(std::FILE*)> stream(std::tmpfile(), &std::fclose);
    ASSERT_NE(stream, nullptr);
    ASSERT_GE(std::fputs("skipped 123456789", stream.get()), 0);
    ASSERT_EQ(std::fseek(stream.get(), 8, SEEK_SET), 0);
    EXPECT_EQ(this->calc.calculate_stream(stream.get()), TypeParam::CHECK);
}

TYPED_TEST(CrcTest, MissingFile) {
    const std::string path = (std::filesystem::temp_directory_path() / "checksum_no_such_file").string();
    try {
        static_cast<void>(this->calc.calculate_file(path));
        FAIL() << "no exception";
    } catch (const std::system_error& error) {
        EXPECT_EQ(error.code(), std::errc::no_such_file_or_directory);
        EXPECT_NE(std::string(error.what()).find(path), std::string::npos) << error.what();
    }
}

// Linux opens a directory and fails only when it is read, which once looked like an empty file.
TYPED_TEST(CrcTest, DirectoryIsNotAnEmptyFile) {
    const std::string path = std::filesystem::temp_directory_path().string();
    EXPECT_THROW(static_cast<void>(this->calc.calculate_file(path)), std::system_error);
}

TYPED_TEST(CrcTest, ReadErrorIsNotTheEndOfTheFile) {
    const std::string path = "/proc/self/mem"; // nothing is mapped at address 0
    if (!std::filesystem::exists(path)) {
        GTEST_SKIP() << "needs Linux";
    }
    EXPECT_THROW(static_cast<void>(this->calc.calculate_file(path)), std::system_error);
}

TYPED_TEST(CrcTest, BufferOfZeroBytes) {
    const TemporaryFile file({1, 2, 3});
    EXPECT_THROW(static_cast<void>(this->calc.calculate_file(file.path(), 0)), std::invalid_argument);
}

// One width only

TEST(Crc32Test, DefaultIsCrc32) {
    EXPECT_EQ(Crc32Calculator().calculate(CHECK_INPUT.data(), CHECK_INPUT.size()), Crc32::CHECK);
}

TEST(Crc64Test, DefaultIsIso) {
    EXPECT_EQ(Crc64Calculator().calculate(CHECK_INPUT.data(), CHECK_INPUT.size()), Crc64Iso::CHECK);
}

TEST(Crc32Test, RefusesCrc64) {
    EXPECT_THROW(Crc32Calculator{CrcType::CRC64_ISO}, std::invalid_argument);
    EXPECT_THROW(Crc32Calculator{CrcType::CRC64_ECMA}, std::invalid_argument);
}

TEST(Crc64Test, RefusesCrc32) {
    EXPECT_THROW(Crc64Calculator{CrcType::CRC32}, std::invalid_argument);
    EXPECT_THROW(Crc64Calculator{CrcType::CRC32C}, std::invalid_argument);
}

TEST(Crc32cTest, VectorsOfRfc3720) {
    Bytes ascending(32);
    for (std::size_t i = 0; i < ascending.size(); ++i) {
        ascending[i] = static_cast<uint8_t>(i);
    }
    const Bytes descending(ascending.rbegin(), ascending.rend());
    const auto crc32c = [](const Bytes& bytes) { return convenience::crc32c(bytes.data(), bytes.size()); };

    EXPECT_EQ(crc32c(Bytes(32, 0x00)), 0x8A9136AAU);
    EXPECT_EQ(crc32c(Bytes(32, 0xFF)), 0x62A8AB43U);
    EXPECT_EQ(crc32c(ascending), 0x46DD794EU);
    EXPECT_EQ(crc32c(descending), 0x113FDB5CU);
}

// The short functions

TEST(ConvenienceTest, Data) {
    const std::string data = "Hello, World!";
    EXPECT_EQ(convenience::crc32(data.data(), data.size()), 0xEC4AC3D0U);
    EXPECT_EQ(convenience::crc32c(data.data(), data.size()), 0x4D551068U);
    EXPECT_EQ(convenience::crc64(data.data(), data.size()), 0xD176C45C2627D9C2ULL);
    EXPECT_EQ(convenience::crc64_ecma(data.data(), data.size()), 0x280633F05C647B2CULL);
}

TEST(ConvenienceTest, Struct) {
    const std::array<char, 9> digits = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    EXPECT_EQ(convenience::crc32_struct(digits), Crc32::CHECK);
    EXPECT_EQ(convenience::crc64_struct(digits), Crc64Iso::CHECK);
}

TEST(ConvenienceTest, File) {
    const std::string text = "This is a test file for CRC calculation.\n"
                             "It contains multiple lines of text.\n"
                             "CRC should be calculated correctly.";
    const TemporaryFile file(Bytes(text.begin(), text.end()));
    EXPECT_EQ(convenience::crc32_file(file.path()), 0x187FDF37U);
    EXPECT_EQ(convenience::crc64_file(file.path()), 0xA31CF243D5BE1E51ULL);
}
