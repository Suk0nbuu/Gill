#pragma once
#include "mathpp.hpp"
namespace gill {
namespace comp {
    struct WorldTransformComponent {
        mpp::mat4f world;
        mpp::quatf rotation;
        bool dirty = true;
    };
}}