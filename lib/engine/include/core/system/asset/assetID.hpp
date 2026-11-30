#pragma once
#include <cstdint>
namespace  gill {
    struct AssetHandle {
        uint32_t index = UINT32_MAX;
        uint32_t generation = 0;

        bool operator==(const AssetHandle&) const = default;
    };
}

