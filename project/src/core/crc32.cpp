#include "core/crc32.h"
#include <cstdio>

namespace parkuchet {

uint32_t computeCrc32(const void* data, size_t size) {
    const auto* bytes = static_cast<const uint8_t*>(data);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= static_cast<uint32_t>(bytes[i]);
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = (crc & 1u) ? 0xEDB88320u : 0u;
            crc = (crc >> 1) ^ mask;
        }
    }
    return ~crc;
}

uint32_t computeCrc32(const std::string& text) {
    return computeCrc32(text.data(), text.size());
}

std::string formatCrc32Hex(uint32_t crc) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%08X", crc);
    return std::string(buf);
}

} // namespace parkuchet
