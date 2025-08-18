#pragma once

#include <cstdint>
#include <array>
#include <fstream>
#include <vector>
#include <string>
#include <type_traits>
#include <memory>

namespace crc {

// Основные типы CRC
enum class CrcType {
    CRC32,
    CRC32C,
    CRC64_ISO,
    CRC64_ECMA
};

// Полиномы для различных типов CRC
template<typename T>
struct CrcPolynoms;

template<>
struct CrcPolynoms<uint32_t> {
    static constexpr uint32_t CRC32 = 0x04C11DB7U;     // IEEE 802.3
    static constexpr uint32_t CRC32C = 0x1EDC6F41U;    // Castagnoli
    static constexpr uint32_t CRC32_REVERSED = 0xEDB88320U;
    static constexpr uint32_t CRC32C_REVERSED = 0x82F63B78U;
};

template<>
struct CrcPolynoms<uint64_t> {
    static constexpr uint64_t CRC64_ISO = 0x000000000000001BULL;    // ISO 3309
    static constexpr uint64_t CRC64_ECMA = 0x42F0E1EBA9EA3693ULL;   // ECMA-182
    static constexpr uint64_t CRC64_ISO_REVERSED = 0xD800000000000000ULL;
    static constexpr uint64_t CRC64_ECMA_REVERSED = 0xC96C5795D7870F42ULL;
};

// Базовый класс для CRC калькуляторов
template<typename CrcType_T>
class CrcCalculatorBase {
public:
    using crc_type = CrcType_T;

protected:
    static constexpr size_t TABLE_SIZE = 256;
    std::array<crc_type, TABLE_SIZE> lookup_table;
    bool table_initialized = false;

    // Инициализация таблицы для быстрого подсчета
    void init_table(crc_type polynomial, bool reversed = true) {
        if (table_initialized) return;

        for (size_t i = 0; i < TABLE_SIZE; ++i) {
            crc_type crc = static_cast<crc_type>(i);

            if (reversed) {
                for (int j = 0; j < 8; ++j) {
                    if (crc & 1) {
                        crc = (crc >> 1) ^ polynomial;
                    } else {
                        crc >>= 1;
                    }
                }
            } else {
                crc <<= (sizeof(crc_type) * 8 - 8);
                for (int j = 0; j < 8; ++j) {
                    if (crc & (crc_type(1) << (sizeof(crc_type) * 8 - 1))) {
                        crc = (crc << 1) ^ polynomial;
                    } else {
                        crc <<= 1;
                    }
                }
            }
            lookup_table[i] = crc;
        }
        table_initialized = true;
    }

    // Прямой подсчет CRC без таблицы
    crc_type calculate_direct(const uint8_t* data, size_t length,
                              crc_type polynomial, crc_type initial = ~crc_type(0)) {
        crc_type crc = initial;

        for (size_t i = 0; i < length; ++i) {
            crc ^= data[i];
            for (int j = 0; j < 8; ++j) {
                if (crc & 1) {
                    crc = (crc >> 1) ^ polynomial;
                } else {
                    crc >>= 1;
                }
            }
        }
        return crc ^ (~crc_type(0));
    }

    // Подсчет через таблицу
    crc_type calculate_table(const uint8_t* data, size_t length,
                             crc_type initial = ~crc_type(0)) {
        if (!table_initialized) {
            throw std::runtime_error("CRC table not initialized");
        }

        crc_type crc = initial;
        for (size_t i = 0; i < length; ++i) {
            crc = lookup_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
        }
        return crc ^ (~crc_type(0));
    }
};

// Специализация для 32-битных CRC
class Crc32Calculator : public CrcCalculatorBase<uint32_t> {
public:
    explicit Crc32Calculator(CrcType type = CrcType::CRC32) : crc_type_(type) {
        switch (type) {
        case CrcType::CRC32:
            init_table(CrcPolynoms<uint32_t>::CRC32_REVERSED);
            break;
        case CrcType::CRC32C:
            init_table(CrcPolynoms<uint32_t>::CRC32C_REVERSED);
            break;
        default:
            throw std::invalid_argument("Unsupported CRC32 type");
        }
    }

    // Подсчет CRC для произвольных данных (через таблицу)
    uint32_t calculate(const void* data, size_t length) {
        return calculate_table(static_cast<const uint8_t*>(data), length);
    }

    // Подсчет CRC для произвольных данных (прямой расчет)
    uint32_t calculate_direct(const void* data, size_t length) {
        uint32_t polynomial = (crc_type_ == CrcType::CRC32) ?
                                  CrcPolynoms<uint32_t>::CRC32_REVERSED :
                                  CrcPolynoms<uint32_t>::CRC32C_REVERSED;
        return CrcCalculatorBase<uint32_t>::calculate_direct(
            static_cast<const uint8_t*>(data), length, polynomial);
    }

    // Подсчет CRC для структур данных
    template<typename T>
    uint32_t calculate_struct(const T& obj) {
        static_assert(std::is_trivially_copyable_v<T>,
                      "Type must be trivially copyable for CRC calculation");
        return calculate(&obj, sizeof(T));
    }

    // Подсчет CRC для файла
    uint32_t calculate_file(const std::string& filename, size_t buffer_size = 8192) {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file: " + filename);
        }

        std::vector<uint8_t> buffer(buffer_size);
        uint32_t crc = ~uint32_t(0);

        while (file.read(reinterpret_cast<char*>(buffer.data()), buffer_size) || file.gcount() > 0) {
            size_t bytes_read = static_cast<size_t>(file.gcount());

            for (size_t i = 0; i < bytes_read; ++i) {
                crc = lookup_table[(crc ^ buffer[i]) & 0xFF] ^ (crc >> 8);
            }
        }

        return crc ^ (~uint32_t(0));
    }

    // Инкрементальный подсчет CRC
    class IncrementalCalculator {
        uint32_t crc_;
        const std::array<uint32_t, 256>& table_;

    public:
        explicit IncrementalCalculator(const std::array<uint32_t, 256>& table)
            : crc_(~uint32_t(0)), table_(table) {}

        void update(const void* data, size_t length) {
            const uint8_t* bytes = static_cast<const uint8_t*>(data);
            for (size_t i = 0; i < length; ++i) {
                crc_ = table_[(crc_ ^ bytes[i]) & 0xFF] ^ (crc_ >> 8);
            }
        }

        template<typename T>
        void update_struct(const T& obj) {
            static_assert(std::is_trivially_copyable_v<T>,
                          "Type must be trivially copyable for CRC calculation");
            update(&obj, sizeof(T));
        }

        uint32_t finalize() const {
            return crc_ ^ (~uint32_t(0));
        }

        void reset() {
            crc_ = ~uint32_t(0);
        }
    };

    IncrementalCalculator create_incremental() {
        return IncrementalCalculator(lookup_table);
    }

private:
    CrcType crc_type_;
};

// Специализация для 64-битных CRC
class Crc64Calculator : public CrcCalculatorBase<uint64_t> {
public:
    explicit Crc64Calculator(CrcType type = CrcType::CRC64_ISO) : crc_type_(type) {
        switch (type) {
        case CrcType::CRC64_ISO:
            init_table(CrcPolynoms<uint64_t>::CRC64_ISO_REVERSED);
            break;
        case CrcType::CRC64_ECMA:
            init_table(CrcPolynoms<uint64_t>::CRC64_ECMA_REVERSED);
            break;
        default:
            throw std::invalid_argument("Unsupported CRC64 type");
        }
    }

    // Подсчет CRC для произвольных данных (через таблицу)
    uint64_t calculate(const void* data, size_t length) {
        return calculate_table(static_cast<const uint8_t*>(data), length);
    }

    // Подсчет CRC для произвольных данных (прямой расчет)
    uint64_t calculate_direct(const void* data, size_t length) {
        uint64_t polynomial = (crc_type_ == CrcType::CRC64_ISO) ?
                                  CrcPolynoms<uint64_t>::CRC64_ISO_REVERSED :
                                  CrcPolynoms<uint64_t>::CRC64_ECMA_REVERSED;
        return CrcCalculatorBase<uint64_t>::calculate_direct(
            static_cast<const uint8_t*>(data), length, polynomial);
    }

    // Подсчет CRC для структур данных
    template<typename T>
    uint64_t calculate_struct(const T& obj) {
        static_assert(std::is_trivially_copyable_v<T>,
                      "Type must be trivially copyable for CRC calculation");
        return calculate(&obj, sizeof(T));
    }

    // Подсчет CRC для файла
    uint64_t calculate_file(const std::string& filename, size_t buffer_size = 8192) {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file: " + filename);
        }

        std::vector<uint8_t> buffer(buffer_size);
        uint64_t crc = ~uint64_t(0);

        while (file.read(reinterpret_cast<char*>(buffer.data()), buffer_size) || file.gcount() > 0) {
            size_t bytes_read = static_cast<size_t>(file.gcount());

            for (size_t i = 0; i < bytes_read; ++i) {
                crc = lookup_table[(crc ^ buffer[i]) & 0xFF] ^ (crc >> 8);
            }
        }

        return crc ^ (~uint64_t(0));
    }

    // Инкрементальный подсчет CRC
    class IncrementalCalculator {
        uint64_t crc_;
        const std::array<uint64_t, 256>& table_;

    public:
        explicit IncrementalCalculator(const std::array<uint64_t, 256>& table)
            : crc_(~uint64_t(0)), table_(table) {}

        void update(const void* data, size_t length) {
            const uint8_t* bytes = static_cast<const uint8_t*>(data);
            for (size_t i = 0; i < length; ++i) {
                crc_ = table_[(crc_ ^ bytes[i]) & 0xFF] ^ (crc_ >> 8);
            }
        }

        template<typename T>
        void update_struct(const T& obj) {
            static_assert(std::is_trivially_copyable_v<T>,
                          "Type must be trivially copyable for CRC calculation");
            update(&obj, sizeof(T));
        }

        uint64_t finalize() const {
            return crc_ ^ (~uint64_t(0));
        }

        void reset() {
            crc_ = ~uint64_t(0);
        }
    };

    IncrementalCalculator create_incremental() {
        return IncrementalCalculator(lookup_table);
    }

private:
    CrcType crc_type_;
};

// Удобные функции-обертки
namespace convenience {

// CRC32 функции
inline uint32_t crc32(const void* data, size_t length) {
    static Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate(data, length);
}

inline uint32_t crc32c(const void* data, size_t length) {
    static Crc32Calculator calc(CrcType::CRC32C);
    return calc.calculate(data, length);
}

template<typename T>
inline uint32_t crc32_struct(const T& obj) {
    static_assert(std::is_trivially_copyable_v<T>,
                  "Type must be trivially copyable for CRC calculation");
    static Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate_struct(obj);
}

inline uint32_t crc32_file(const std::string& filename) {
    Crc32Calculator calc(CrcType::CRC32);
    return calc.calculate_file(filename);
}

// CRC64 функции
inline uint64_t crc64(const void* data, size_t length) {
    static Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate(data, length);
}

inline uint64_t crc64_ecma(const void* data, size_t length) {
    static Crc64Calculator calc(CrcType::CRC64_ECMA);
    return calc.calculate(data, length);
}

template<typename T>
inline uint64_t crc64_struct(const T& obj) {
    static_assert(std::is_trivially_copyable_v<T>,
                  "Type must be trivially copyable for CRC calculation");
    static Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate_struct(obj);
}

inline uint64_t crc64_file(const std::string& filename) {
    Crc64Calculator calc(CrcType::CRC64_ISO);
    return calc.calculate_file(filename);
}

} // namespace convenience

} // namespace crc
