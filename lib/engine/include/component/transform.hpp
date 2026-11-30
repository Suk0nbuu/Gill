#pragma once
#include "mathpp.hpp"
namespace gill {
    namespace comp {
        struct TransformComponent {
            mpp::vec3f position;
            mpp::quatf rotation;
            mpp::vec3f scale;


            mpp::mat4f getMatrix() const {
                mpp::mat4f aMatrix;
                aMatrix = mpp::translate(aMatrix, position);
                aMatrix = aMatrix * mpp::QuatToMat4(rotation);
                aMatrix = mpp::scale(aMatrix,scale);
                return aMatrix;
            }

            TransformComponent() : position {0.0f,0.0f,0.0f}, rotation(), scale {1.0f,1.0f,1.0f} {}

        };
    }
}