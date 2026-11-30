#pragma once
#include "mat4.hpp"
#include <cstdint>
#include <memory>
#include "core/system/asset/asset.hpp"
#include "render/shader/shader.hpp"
#include "render/texture/texture.hpp"
#include "component/material.hpp"
#include "component/mesh.hpp"
#include "core/system/light/light.hpp"
#include "core/system/mesh/mesh.hpp"
#include "render/shader/shaderVariant.hpp"
#include "render/data/uniform.hpp"
#include "shaderGraph/codegen.hpp"
namespace gill {
    class LightSystem;
    class ArmatureSystem;
    class TransformSystem;
    class Scene;
    class MeshSystem;
    class MaterialSystem;
    class Hierarchy;

    using Entity = uint32_t;





    enum class ViewportMode : int {
        Solid = 1,
        Textured = 2,
        Rendered = 3
    };

    class Renderer {
    public:
        ~Renderer();
        void Init(Scene* scene,TransformSystem* transformSystem, MeshSystem* meshSystem,MaterialSystem* materialSystem,ArmatureSystem* armatureSystem,Hierarchy* hierarchy);
        void renderScene(const Scene* scene,const mpp::mat4f& view,const mpp::mat4f& projection,const mpp::vec3f& viewVec);
        void SetViewportMode(ViewportMode mode);
        ViewportMode GetViewportMode();
        void UploadGraphMaterial(const Material& m, const CodegenResult& prog, const Shader& s) const;
    private:
        void UploadMaterial(const Material& m, const Shader& s) const;
        const Texture* FindMaterialTexture(const Material& m) const;
        void UploadSkinningPalette(const Scene* scene, Entity entity);
        void UploadLight();
        const comp::ArmatureComponent* FindArmature(const Scene* scene, Entity e) const;
        void UploadCamera(const mpp::mat4f& view, const mpp::mat4f& proj, const mpp::vec3f& camPos);
        void DrawEntity(const Scene* scene, Entity entity, const mpp::mat4f& view,const comp::MeshComponent& meshComp, const mpp::mat4f& proj,const mpp::vec3f& viewVec);
        std::unique_ptr<Shader> solidShader;
        std::unique_ptr<Shader> textureShader;
        std::unique_ptr<Texture> matCapTexture;
        std::unique_ptr<Texture> fallBackTexture;
        std::unique_ptr<UniformBuffer> up_cameraUBO;
        std::unique_ptr<UniformBuffer> up_lightUBO;
        std::unique_ptr<UniformBuffer> up_skinUBO;
        std::unique_ptr<LightSystem> up_lightSystem;
        ShaderVariantCache m_shaderCache;
        Scene* p_scene;
        TransformSystem* p_transformSystem;
        MeshSystem* p_meshSystem;
        MaterialSystem* p_materialSystem;
        ArmatureSystem* p_armatureSystem;
        Hierarchy* p_hierarchy;
        ViewportMode em_viewportMode = ViewportMode::Solid;
    };
}