#pragma once
#include "mathpp.hpp"
namespace gill {
    struct Vertex {
        mpp::vec3f position;
        mpp::vec3f normal;
        mpp::vec2f uv;
    };

    struct SkinnedVertex {
        mpp::vec3f position;
        mpp::vec3f normal;
        mpp::vec2f uv;
        mpp::vec4i boneIndices{-1, -1, -1, -1};
        mpp::vec4f boneWeights{0.0f, 0.0f, 0.0f, 0.0f};
    };
}