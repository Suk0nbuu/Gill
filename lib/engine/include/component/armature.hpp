#pragma once
#include "mathpp.hpp"
namespace gill {
    struct Transform {
        mpp::vec3f position = {0.0f,0.0f,0.0f};
        mpp::quatf rotation = mpp::quatf();
        mpp::vec3f scale = {1.0f,1.0f,1.0f};
    };

    struct Armature {
        std::vector<std::string> boneNames;
        std::vector<int> parentIndices;              // -1 for root
        std::vector<mpp::mat4f> inverseBindPoses; // one per bone, same order as boneNames
        std::vector<Transform> restTransforms; // each bone's local transform at bind time, read from the file
    };

    namespace comp {
        struct ArmatureComponent {
            Armature armature;
            std::vector<Transform> currentLocalPose; //for sampler
        };
    }
}