#include "editor/gizmo/gizmoAdapter.hpp"
#include "editor/gizmo/transformController.hpp"
#include "editor/gizmo/transformData.hpp"
#include "editor/selector/selectionManager.hpp"
#include "editor/gizmo/gizmo.hpp"
namespace gill {
    void GizmoAdapter::Init(Gizmo* gizmo, TransformController* controller, TransformData* gizmoData, SelectionManager* selectionManager) {
        p_gizmo = gizmo;
        p_controller = controller;
        p_gizmoData = gizmoData;
        p_selectionManager = selectionManager;
    }

    void GizmoAdapter::OnMouseMove(int mx, int my) {
        if (!p_gizmoData->visible) return;
        if (!p_selectionManager->GetActiveSelected().has_value()) return;
        // p_gizmo->UpdateHighlight(mx, my, p_controller->GetActiveAxis(), p_controller->IsDragging());
    }

    bool GizmoAdapter::OnMouseDown(int mx, int my, const mpp::mat4f& view, const mpp::mat4f& proj, TransformAxis axis) {
        if (!p_gizmoData->visible) return false;
        if (p_controller->IsDragging()) return false;
        if (!p_selectionManager->GetActiveSelected().has_value()) return false;


        if (axis == TransformAxis::None) return false;

        p_gizmoData->axis = axis;
        p_controller->Begin(view, proj, static_cast<float>(mx), static_cast<float>(my));
        return true;
    }

    void GizmoAdapter::OnMouseUp() {
        if (p_controller->IsDragging()) {
            p_controller->End();
        }
    }

    GizmoAdapter::~GizmoAdapter() = default;
}