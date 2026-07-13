#pragma once
#include <cstdint>
#include <span>

namespace ignis {

uint64_t xxhash64(std::span<const uint8_t> data, uint64_t seed = 0);

} // namespace ignis
