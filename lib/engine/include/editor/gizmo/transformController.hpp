#pragma once
#include "gizmo.hpp"
#include "mathpp.hpp"
#include "transformData.hpp"
#include <unordered_map>
#include <unordered_set>

namespace gill {
    class TransformSystem;
    class Hierarchy;
    class SelectionManager;
    using Entity = uint32_t;
    struct Ray;

    class TransformController {
    public:
        ~TransformController();
        void Init(float width, float height,TransformData* gizmoData,TransformSystem* transformSystem,SelectionManager* selectionManager,Hierarchy* hierarchy);
        void Begin(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY);
        bool Apply(const mpp::mat4f& view, const mpp::mat4f& proj,float mouseX, float mouseY);
        void Cancel();
        TransformAxis GetActiveAxis() const;
        bool IsDragging();
        void SetViewportSize(float width, float height) { m_width = width; m_height = height; }   // mouse coords are viewport-local
        void End();
        TransformMode GetMode();
        void AddScreenCorrection(const mpp::vec2f& delta);
        void SetMode(const TransformMode& mode);
        void EnterMode(TransformMode mode, const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY);
        void HandleAxisKey(TransformAxis axis, const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY);
    private:
        bool IntersectPlane(const mpp::vec3f& planeNormal, const mpp::vec3f& planePoint,const Ray& ray, float& outT) const;
        void ComputeNDC(float &x, float &y,float mouseX,float mouseY) const ;
        mpp::vec3f ComputeMedianPos(const std::unordered_set<Entity>& selected);
        mpp::vec3f GetAxis();
        mpp::vec3f GetAxisFor(Entity entity);



        mpp::vec3f GetCameraPosition(const mpp::mat4f& view) const ;
        mpp::vec3f GetViewPlaneNormal(const mpp::mat4f& view) const;
        mpp::vec3f GetRotateNormal(const mpp::mat4f& view) const;
        void CalculateAngle(float mouseX, float mouseY);
        bool ProjectRayOntoAxis(const mpp::vec3f& axisDir, const Ray& ray, float& outT) const;
        mpp::vec2f ComputePixelCoordinates(const mpp::vec4f& ndc);
        Ray GetMouseRay(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) const;;
        bool ContinueTranslate(const mpp::mat4f& view,const mpp::mat4f& proj,float mouseX,float mouseY,float& outT);
        bool ContinueScale(const mpp::mat4f& view,const mpp::mat4f& proj,float mouseX,float mouseY,mpp::vec3f& outValue);
        bool ContinueRotate(const mpp::mat4f& view,const mpp::mat4f& proj,float mouseX,float mouseY,mpp::quatf& outValue);
        bool ContinueTranslateFree(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY, mpp::vec3f& outDelta);
        void DrawCursor(const TransformMode& mode);
        void RebaseDragStart(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) ;
        bool isDragging = false;
        TransformData* p_gizmoData;
        TransformSystem* p_transformSystem;
        SelectionManager* p_selectionManager;
        Hierarchy* p_hierarchy;
        mpp::vec3f m_pivotStartPos;
        mpp::vec3f m_dragStartRadial;
        mpp::vec3f m_dragStartPlaneHit;
        mpp::vec2f m_screenCorrection{};
        float m_scaleStartT;
        std::unordered_map<Entity,TransformSnapshot> um_worldTransforms;
        float m_width, m_height;
        mpp::vec2f m_pivotPos;// screenSpace
        mpp::vec2f m_prevVec;
        mpp::vec3f m_transformAxis;
        float m_totalAngle;

        static constexpr float minDenom = 0.01f;
        static constexpr float sensitivity = 0.4f;
    };
}

