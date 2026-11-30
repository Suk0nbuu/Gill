#pragma once
#include <vector>
#include "mathpp.hpp"
#include <string>
#include "component/armature.hpp"
#include "cgltf.h"

namespace gill {
    Armature BuildArmatureFromSkin(const cgltf_skin* skin,const cgltf_data* data);


    class ArmatureSystem {
    public:
        ~ArmatureSystem();
        std::vector<mpp::mat4f> ComputeWorldTransforms(const comp::ArmatureComponent& armComp) const;
        std::vector<mpp::mat4f> ComputeSkinningPalette(const comp::ArmatureComponent& armComp) const;
        void ResetToBindPose(comp::ArmatureComponent& armComp) const;
    private:
        std::vector<mpp::mat4f> ComposeLocalMatrices(const std::vector<Transform>& transform) const;
    };
}