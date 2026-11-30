#pragma once
#include "component/entity.hpp"
#include "component/light.hpp"
namespace gill {
    struct EngineContext;
    Entity SpawnLight(EngineContext& ctx, comp::LightType type = comp::LightType::Point);
}