#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

#include <crc.hpp>

namespace {

// Has 3 bytes of padding after kind, so its members go in one by one.
struct Message {
    std::uint8_t kind;
    std::uint32_t number;
};

} // namespace

int main(int argc, const char* const argv[]) {
    try {
        std::cout << std::hex << std::setfill('0');

        const std::string text = "123456789";
        std::cout << "CRC-32 of a string:  " << std::setw(8) << crc::convenience::crc32(text.data(), text.size())
                  << '\n';

        // Data that comes in parts, here with another algorithm
        const crc::Crc64Calculator xz(crc::CrcType::CRC64_ECMA);
        auto parts = xz.create_incremental();
        parts.update("1234", 4);
        parts.update("56789", 5);
        std::cout << "CRC-64 of its parts: " << std::setw(16) << parts.finalize() << '\n';

        const Message message{1, 42};
        auto members = crc::Crc32Calculator().create_incremental();
        members.update_struct(message.kind);
        members.update_struct(message.number);
        std::cout << "CRC-32 of a struct:  " << std::setw(8) << members.finalize() << '\n';

        for (int i = 1; i < argc; ++i) {
            std::cout << "CRC-32 of " << argv[i] << ": " << std::setw(8) << crc::convenience::crc32_file(argv[i])
                      << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
