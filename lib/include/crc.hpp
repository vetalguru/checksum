// CRC-32 and CRC-64 in one header, C++17, no dependencies.
// https://github.com/vetalguru/checksum
//
// Copyright (c) 2025-2026 Vitalii Shkibtan
// SPDX-License-Identifier: MIT

#ifndef CRC_CHECKSUM_HPP
#define CRC_CHECKSUM_HPP

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <vector>

namespace crc {

// The names in the catalogue of CRC algorithms (https://reveng.sourceforge.io/crc-catalogue/), where they differ:
enum class CrcType {
    CRC32,     // CRC-32/ISO-HDLC: zip, gzip, PNG, Ethernet
    CRC32C,    // CRC-32/ISCSI: iSCSI, ext4, Btrfs
    CRC64_ISO, // CRC-64/GO-ISO: hash/crc64 of Go with its ISO table
    CRC64_ECMA // CRC-64/XZ: xz. Not CRC-64/ECMA-182, which has the same polynomial but another bit order
};

template<typename T>
struct CrcPolynoms;

template<>
struct CrcPolynoms<uint32_t> {
    static constexpr uint32_t CRC32 = 0x04C11DB7U;  // IEEE 802.3
    static constexpr uint32_t CRC32C = 0x1EDC6F41U; // Castagnoli
    static constexpr uint32_t CRC32_REVERSED = 0xEDB88320U;
    static constexpr uint32_t CRC32C_REVERSED = 0x82F63B78U;
};

template<>
struct CrcPolynoms<uint64_t> {
    static constexpr uint64_t CRC64_ISO = 0x000000000000001BULL;  // ISO 3309
    static constexpr uint64_t CRC64_ECMA = 0x42F0E1EBA9EA3693ULL; // ECMA-182
    static constexpr uint64_t CRC64_ISO_REVERSED = 0xD800000000000000ULL;
    static constexpr uint64_t CRC64_ECMA_REVERSED = 0xC96C5795D7870F42ULL;
};

// What Crc32Calculator and Crc64Calculator have in common. A calculator does not change after its construction,
// so several threads may use the same one.
template<typename CrcType_T>
class CrcCalculatorBase {
public:
    using crc_type = CrcType_T;

    static constexpr std::size_t TABLE_SIZE = 256;
    static constexpr std::size_t DEFAULT_BUFFER_SIZE = 8192;

    // The CRC of data that comes in parts. It does not need the calculator that created it any more.
    class IncrementalCalculator {
    public:
        explicit IncrementalCalculator(const std::array<crc_type, TABLE_SIZE>& table) : table_(table) {}

        void update(const void* data, std::size_t length) { crc_ = process(table_, crc_, data, length); }

        // See the note on padding at calculate_struct().
        template<typename T>
        void update_struct(const T& obj) {
            static_assert(std::is_trivially_copyable_v<T>, "Type must be trivially copyable for CRC calculation");
            update(&obj, sizeof(T));
        }

        // The CRC of everything so far. More data may follow.
        [[nodiscard]] crc_type finalize() const { return crc_ ^ ALL_ONES; }

        void reset() { crc_ = ALL_ONES; }

    private:
        std::array<crc_type, TABLE_SIZE> table_;
        crc_type crc_ = ALL_ONES;
    };

    [[nodiscard]] crc_type calculate(const void* data, std::size_t length) const {
        return process(lookup_table_, ALL_ONES, data, length) ^ ALL_ONES;
    }

    // The same bit by bit, without the table. Much slower, useful to check the table.
    [[nodiscard]] crc_type calculate_direct(const void* data, std::size_t length) const {
        const auto* bytes = static_cast<const uint8_t*>(data);
        crc_type crc = ALL_ONES;
        for (std::size_t i = 0; i < length; ++i) {
            crc = process_bits(crc ^ bytes[i], polynomial_);
        }
        return crc ^ ALL_ONES;
    }

    // The CRC of the object as it lies in memory. Mind two things:
    // - Padding between the members counts too, and its value is unspecified: two equal objects may give different
    //   results. For a type with padding, pass the members one by one to an IncrementalCalculator.
    // - The result depends on the byte order and the type sizes of the machine.
    template<typename T>
    [[nodiscard]] crc_type calculate_struct(const T& obj) const {
        static_assert(std::is_trivially_copyable_v<T>, "Type must be trivially copyable for CRC calculation");
        return calculate(&obj, sizeof(T));
    }

    // Reads the file to its end. Throws std::system_error (a std::runtime_error) if it can't be opened or read.
    [[nodiscard]] crc_type calculate_file(const std::string& filename,
                                          std::size_t buffer_size = DEFAULT_BUFFER_SIZE) const {
        const std::unique_ptr<std::FILE, FileCloser> file(open(filename));
        if (!file) {
            const int error = errno; // before the next line can change it
            throw std::system_error(error, std::generic_category(), "Cannot open file: " + filename);
        }
        return process_stream(file.get(), buffer_size, "Cannot read file: " + filename);
    }

    // The same for a stream that is already open, such as stdin. On Windows it must be in binary mode.
    [[nodiscard]] crc_type calculate_stream(std::FILE* stream, std::size_t buffer_size = DEFAULT_BUFFER_SIZE) const {
        return process_stream(stream, buffer_size, "Cannot read stream");
    }

    [[nodiscard]] IncrementalCalculator create_incremental() const { return IncrementalCalculator(lookup_table_); }

protected:
    explicit CrcCalculatorBase(crc_type reversed_polynomial) : polynomial_(reversed_polynomial) {
        for (std::size_t i = 0; i < TABLE_SIZE; ++i) {
            lookup_table_[i] = process_bits(static_cast<crc_type>(i), polynomial_);
        }
    }

private:
    static constexpr crc_type ALL_ONES = static_cast<crc_type>(~crc_type{0});

    struct FileCloser {
        void operator()(std::FILE* file) const noexcept { static_cast<void>(std::fclose(file)); }
    };

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4996) // MSVC advises fopen_s, which is not portable
#endif
    static std::FILE* open(const std::string& filename) { return std::fopen(filename.c_str(), "rb"); }
#ifdef _MSC_VER
#pragma warning(pop)
#endif

    static crc_type process_bits(crc_type crc, crc_type polynomial) {
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) != 0 ? (crc >> 1U) ^ polynomial : crc >> 1U;
        }
        return crc;
    }

    static crc_type process(const std::array<crc_type, TABLE_SIZE>& table, crc_type crc, const void* data,
                            std::size_t length) {
        const auto* bytes = static_cast<const uint8_t*>(data);
        for (std::size_t i = 0; i < length; ++i) {
            crc = table[static_cast<std::size_t>((crc ^ bytes[i]) & 0xFFU)] ^ (crc >> 8U);
        }
        return crc;
    }

    [[nodiscard]] crc_type process_stream(std::FILE* stream, std::size_t buffer_size,
                                          const std::string& error_message) const {
        if (buffer_size == 0) {
            throw std::invalid_argument("The buffer size must not be 0");
        }

        std::vector<uint8_t> buffer(buffer_size);
        crc_type crc = ALL_ONES;
        std::size_t bytes_read = 0;
        while ((bytes_read = std::fread(buffer.data(), 1, buffer.size(), stream)) > 0) {
            crc = process(lookup_table_, crc, buffer.data(), bytes_read);
        }
        // Without this check, a disk error or a directory would look like the end of the file.
        if (std::ferror(stream) != 0) {
            throw std::system_error(errno, std::generic_category(), error_message);
        }
        return crc ^ ALL_ONES;
    }

    crc_type polynomial_;
    std::array<crc_type, TABLE_SIZE> lookup_table_{};
};

class Crc32Calculator : public CrcCalculatorBase<uint32_t> {
public:
    // Throws std::invalid_argument for a CRC-64 type.
    explicit Crc32Calculator(CrcType type = CrcType::CRC32) : CrcCalculatorBase(polynomial_of(type)) {}

private:
    static uint32_t polynomial_of(CrcType type) {
        switch (type) {
        case CrcType::CRC32:
            return CrcPolynoms<uint32_t>::CRC32_REVERSED;
        case CrcType::CRC32C:
            return CrcPolynoms<uint32_t>::CRC32C_REVERSED;
        default:
            throw std::invalid_argument("Unsupported CRC32 type");
        }
    }
};

class Crc64Calculator : public CrcCalculatorBase<uint64_t> {
public:
    // Throws std::invalid_argument for a CRC-32 type.
    explicit Crc64Calculator(CrcType type = CrcType::CRC64_ISO) : CrcCalculatorBase(polynomial_of(type)) {}

private:
    static uint64_t polynomial_of(CrcType type) {
        switch (type) {
        case CrcType::CRC64_ISO:
            return CrcPolynoms<uint64_t>::CRC64_ISO_REVERSED;
        case CrcType::CRC64_ECMA:
            return CrcPolynoms<uint64_t>::CRC64_ECMA_REVERSED;
        default:
            throw std::invalid_argument("Unsupported CRC64 type");
        }
    }
};

namespace convenience {

inline uint32_t crc32(const void* data, std::size_t length) {
    static const Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate(data, length);
}

inline uint32_t crc32c(const void* data, std::size_t length) {
    static const Crc32Calculator calc(CrcType::CRC32C);
    return calc.calculate(data, length);
}

// See the note on padding at calculate_struct().
template<typename T>
uint32_t crc32_struct(const T& obj) {
    static const Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate_struct(obj);
}

inline uint32_t crc32_file(const std::string& filename) {
    const Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate_file(filename);
}

inline uint64_t crc64(const void* data, std::size_t length) {
    static const Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate(data, length);
}

inline uint64_t crc64_ecma(const void* data, std::size_t length) {
    static const Crc64Calculator calc(CrcType::CRC64_ECMA);
    return calc.calculate(data, length);
}

// See the note on padding at calculate_struct().
template<typename T>
uint64_t crc64_struct(const T& obj) {
    static const Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate_struct(obj);
}

inline uint64_t crc64_file(const std::string& filename) {
    const Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate_file(filename);
}

} // namespace convenience

} // namespace crc

#endif // CRC_CHECKSUM_HPP
