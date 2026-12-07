#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace parkuchet {

uint32_t computeCrc32(const void* data, size_t size);
uint32_t computeCrc32(const std::string& text);
std::string formatCrc32Hex(uint32_t crc);

} // namespace parkuchet
