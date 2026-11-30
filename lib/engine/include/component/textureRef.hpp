#pragma once
#include <string>
#include "core/system/asset/assetID.hpp"
namespace gill {
    struct TextureRef {
        std::string path;
        AssetHandle handle;
    };
}