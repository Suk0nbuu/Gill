#pragma once
#include "mathpp.hpp"
namespace gill {
    struct Ray {
        mpp::vec3f origin;
        mpp::vec3f direction;
    };

    Ray ScreenToRay(float ndcX,float ndcY,const mpp::mat4f& view,const mpp::mat4f& projection);

    bool RaySphereIntersect(const Ray& ray, const mpp::vec3f& origin, float radius);
}