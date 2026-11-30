#pragma once
#include "mathpp.hpp"
#include "transformData.hpp"
#include <memory>
#include "editor/picker/pickerData.hpp"

namespace gill {
    class Scene;
    class Mesh;
    class Shader;
    class Picker;
    using Entity = uint32_t;
    class TransformSystem;
    class SelectionManager;


    class Gizmo {
    public:

        void Init(unsigned int width,unsigned int height,TransformData* gizmoData,TransformSystem* transformSystem,SelectionManager* selectionManager);
        void Render(Scene* scene,const mpp::vec3f& gizmoPosition, const mpp::vec3f& cameraPos);
        void RenderIDs(const mpp::vec3f& gizmoPosition, const mpp::vec3f& cameraPos);
        // void UpdateHighlight(int x, int y,TransformAxis dragAxis,bool isDragging = false);
        void DrawOriginMarker(const mpp::vec3f& gizmoPosition);
        TransformAxis ReadAxisFrom(editor::Pixel pixel);


        ~Gizmo();

    private:
        void DrawAxis(const mpp::vec3f& gizmoPosition, const mpp::mat4f& axisRotation,const mpp::vec3f& color, float scale);
        void DrawAxisID(const mpp::vec3f& gizmoPosition, const mpp::mat4f& axisRotation, float scale, unsigned int ID);
        void ComputeAxisRotations(Entity entity, mpp::mat4f& outRotX, mpp::mat4f& outRotY, mpp::mat4f& outRotZ) const;
        std::unique_ptr<Mesh> up_translateMesh;
        std::unique_ptr<Mesh> up_rotateMesh;
        std::unique_ptr<Mesh> up_scaleMesh;
        std::unique_ptr<Mesh> up_planeMesh;
        std::unique_ptr<Shader> up_gizmoShader;
        std::unique_ptr<Shader> up_gizmoShaderID;

        unsigned int m_originVBO,m_originVAO; //TODO : Make a handler for this
        float m_AxisHeight = 1.0f;
        Picker* p_picker;
        TransformData* p_gizmoData;
        TransformAxis em_highlightedAxis = TransformAxis::None;
        TransformSystem* p_transformSystem;
        SelectionManager* p_selectionManager;
    };
}