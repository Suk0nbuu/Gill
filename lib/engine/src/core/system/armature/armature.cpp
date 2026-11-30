#include "core/system/armature/armature.hpp"

#include <ranges>
namespace gill {
    namespace {
        std::string ResolveNodeName(const cgltf_node* node, const cgltf_data* data) {
            if (!node->name || node->name[0] == '\0') {
                size_t index = node - data->nodes;
                return "node_" + std::to_string(index);
            }
            return node->name;
        }
    }

    Armature BuildArmatureFromSkin(const cgltf_skin* skin,const cgltf_data* data) {
        Armature armature;
        size_t boneCount = skin->joints_count;

        armature.boneNames.resize(boneCount);
        armature.parentIndices.resize(boneCount);
        armature.inverseBindPoses.resize(boneCount);
        armature.restTransforms.resize(boneCount);

        for (size_t i = 0; i < boneCount; ++i) {
            cgltf_node* joint = skin->joints[i];
            armature.boneNames[i] = ResolveNodeName(joint,data);
            Transform transform;


            cgltf_float pos [3], rot[4], scale[3];
            if (joint->has_translation) {
                pos[0] = joint->translation[0];
                pos[1] = joint->translation[1];
                pos[2] = joint->translation[2];
                transform.position = {pos[0], pos[1], pos[2]};
            }
            else if (joint->has_rotation) {
                rot[0] = joint->rotation[3]; //w
                rot[1] = joint->rotation[3]; //x
                rot[2] = joint->rotation[3];// y
                rot[3] = joint->rotation[3];// z
                transform.rotation = {rot[0], rot[1], rot[2], rot[3]};
            }
            else if (joint->has_scale) {
                scale[0] = joint->scale[0];
                scale[1] = joint->scale[1];
                scale[2] = joint->scale[2];
                transform.scale = {scale[0], scale[1], scale[2]};
            }
            else if (joint->has_matrix) {
                mpp::mat4f mat = mpp::MakeMat4FromColumnMajorElements<float>(joint->matrix);
                transform.position = mpp::TranslateFromMat4(mat);
                transform.scale = mpp::ScaleFromMat4(mat);
                transform.rotation  = mpp::QuatFromMat4(mat);
            }

            int parentIndex = -1;
            if (joint->parent) {
                for (size_t j = 0; j < boneCount; ++j) {
                    if (skin->joints[j] == joint->parent) {
                        parentIndex = static_cast<int>(j);
                        break;
                    }
                }
            }

            armature.parentIndices[i] = parentIndex;
            armature.restTransforms[i] = transform;
        }

        if (skin->inverse_bind_matrices) {
            for (size_t i = 0; i < boneCount; ++i) {
                float m[16];
                cgltf_accessor_read_float(skin->inverse_bind_matrices, i, m, 16);
                armature.inverseBindPoses[i] = mpp::MakeMat4FromColumnMajorElements<float>(m);
            }
        } else {
            for (size_t i = 0; i < boneCount; ++i) {
                armature.inverseBindPoses[i] = mpp::mat4f();
            }
        }

        return armature;
    }

    std::vector<mpp::mat4f> ArmatureSystem::ComputeWorldTransforms(const comp::ArmatureComponent& armComp) const {
        const Armature& arm = armComp.armature;
        std::vector<mpp::mat4f> local = ComposeLocalMatrices(armComp.currentLocalPose);
        std::vector<mpp::mat4f> world(arm.boneNames.size());
        for (size_t i = 0; i < arm.boneNames.size(); ++i) {
            int parent = arm.parentIndices[i];
            world[i] = (parent == -1) ? local[i] : world[parent] * local[i];
        }
        return world;
    }

    std::vector<mpp::mat4f> ArmatureSystem::ComputeSkinningPalette(const comp::ArmatureComponent& armComp) const {
        std::vector<mpp::mat4f> world = ComputeWorldTransforms(armComp);
        std::vector<mpp::mat4f> palette(world.size());
        for (size_t i = 0; i < world.size(); ++i) {
            palette[i] = world[i] * armComp.armature.inverseBindPoses[i];
        }
        return palette;
    }

    void ArmatureSystem::ResetToBindPose(comp::ArmatureComponent& armComp) const {
        armComp.currentLocalPose = armComp.armature.restTransforms;
    }


    std::vector<mpp::mat4f> ArmatureSystem::ComposeLocalMatrices(const std::vector<Transform> &transform) const {
        std::vector<mpp::mat4f> localPose(transform.size());
        int count = -1;
        for (size_t i = 0; i < transform.size(); ++i) {
            const auto& t = transform[i];
            mpp::mat4f mat = mpp::mat4f();
            mat = mpp::translate(mat,t.position);
            mat = mat * mpp::QuatToMat4(t.rotation);
            mat = mpp::scale(mat,t.scale);
            localPose[i] = mat;
        }
        return localPose;
    }

    ArmatureSystem::~ArmatureSystem() = default;
}