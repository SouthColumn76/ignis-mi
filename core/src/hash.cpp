#include "ignis/hash.h"
#define XXH_STATIC_LINKING_ONLY
#include <xxhash.h>

namespace ignis {

uint64_t xxhash64(std::span<const uint8_t> data, uint64_t seed)
{
    return XXH64(data.data(), data.size(), seed);
}

} // namespace ignis
