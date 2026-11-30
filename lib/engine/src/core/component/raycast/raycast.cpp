#include "core/component/raycast/raycast.hpp"
namespace gill {
    Ray ScreenToRay(float ndcX, float ndcY, const mpp::mat4f &view, const mpp::mat4f &projection) {


        mpp::mat4f invProjView = mpp::inverse(projection*view);

        mpp::vec4f rayStartNDC = {ndcX,ndcY,-1.0f,1.0f};
        mpp::vec4f rayEndNDC = {ndcX,ndcY,1.0f,1.0f};

        mpp::vec4f rayStartWorldHomogenous = invProjView * rayStartNDC;
        mpp::vec4f rayEndWorldHomogenous = invProjView * rayEndNDC;

        mpp::vec3f rayStartWorld = rayStartWorldHomogenous / rayStartWorldHomogenous.w;
        mpp::vec3f rayEndWorld = rayEndWorldHomogenous / rayEndWorldHomogenous.w;


        Ray ray;
        ray.origin = rayStartWorld;
        ray.direction = mpp::normalize(rayEndWorld-rayStartWorld);


        return ray;
    }

    bool RaySphereIntersect(const Ray &ray, const mpp::vec3f &origin, float radius) {
        mpp::vec3f Ro = ray.origin - origin;
        float a = dot(ray.direction,ray.direction);
        float b = dot(2.0f * Ro,ray.direction);
        float c = dot ( Ro,Ro) - (radius*radius);

        float det = (b*b) - 4.0f * a * c;

        return det>=0;

    }
}