#pragma once
#include "mathpp.hpp"
#include "editor/gizmo/transformData.hpp"
namespace gill {
    class Gizmo;
    class TransformController;
    class SelectionManager;



    class GizmoAdapter {
    public:
        void Init(Gizmo* gizmo, TransformController* controller, TransformData* gizmoData, SelectionManager* selectionManager);

        void OnMouseMove(int mx, int my); // call every frame regardless of button state — drives hover highlight
        bool OnMouseDown(int mx, int my, const mpp::mat4f& view, const mpp::mat4f& proj,TransformAxis axis);
        void OnMouseUp();
        ~GizmoAdapter();

    private:
        Gizmo* p_gizmo;
        TransformController* p_controller;
        TransformData* p_gizmoData;
        SelectionManager* p_selectionManager;
    };
}