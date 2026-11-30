#pragma once
#include "mathpp.hpp"
namespace gill {
    struct CameraBlock {
        mpp::mat4f view;         // 64
        mpp::mat4f projection;   // 64
        float cameraPos[4];         // 16 (xyz used, w padding)
    };
    static_assert(sizeof(mpp::mat4f) == 64, "std140 mat4 layout");
    static_assert(sizeof(CameraBlock) == 144, "CameraBlock must match the shader block");
}