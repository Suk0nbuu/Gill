#include "editor/gizmo/transformController.hpp"
#include "core/component/raycast/raycast.hpp"
#include "core/system/transform/transform.hpp"
#include "editor/selector/selectionManager.hpp"
#include "core/system/hierarchy/hierarchy.hpp"

namespace gill {
    TransformAxis TransformController::GetActiveAxis() const {
        return p_gizmoData->axis;
    }

    TransformController::~TransformController() = default;

    void TransformController::Init(float width, float height,TransformData* gizmoData,TransformSystem* transformSystem,SelectionManager* selectionManager,Hierarchy* hierarchy) {
        m_width = width;
        m_height = height;
        p_gizmoData = gizmoData;
        p_transformSystem = transformSystem;
        p_selectionManager = selectionManager;
        p_hierarchy = hierarchy;
    }

    bool TransformController::IsDragging() {
        return isDragging;
    }

    void TransformController::Begin(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) {
        if (isDragging) return;
        if (!p_selectionManager->GetActiveSelected().has_value()) return;
        m_screenCorrection = {0.0f, 0.0f};
        m_transformAxis = GetAxis();
        auto selected = p_selectionManager->GetAllSelected();
        m_pivotStartPos = ComputeMedianPos(selected);
        m_prevVec = {mouseX,mouseY};
        m_totalAngle = 0.0f;
        mpp::vec4f pivot4 = {m_pivotStartPos.x,m_pivotStartPos.y,m_pivotStartPos.z,1};
        pivot4 = proj * view * pivot4;
        if (pivot4.w <= 0) return;
        pivot4 = {pivot4.x/ pivot4.w,pivot4.y/pivot4.w,pivot4.z/pivot4.w,pivot4.w/pivot4.w};
        m_pivotPos = ComputePixelCoordinates(pivot4);


        for (auto entity : selected) {
            const auto& worldTransform = p_transformSystem->GetWorldTransform(entity);
            TransformSnapshot snapshot;
            snapshot.worldPos = mpp::TranslateFromMat4(worldTransform);
            snapshot.worldRot = p_transformSystem->GetWorldRotation(entity);
            snapshot.worldScale = mpp::ScaleFromMat4(worldTransform);
            um_worldTransforms.insert({entity, snapshot});
        }

        Ray ray = GetMouseRay(view, proj, mouseX, mouseY);

        switch (p_gizmoData->mode) {
            case TransformMode::Rotate: {
                float t{};
                if (IntersectPlane(GetRotateNormal(view), m_pivotStartPos, ray, t)) {
                    m_dragStartRadial = ray.origin + ray.direction * t - m_pivotStartPos;
                }
                break;
            }
            case TransformMode::Scale: {
                if (p_gizmoData->axis == TransformAxis::None) {
                    float t{};
                    if (IntersectPlane(GetViewPlaneNormal(view), m_pivotStartPos, ray, t)) {
                        mpp::vec3f hitPoint = ray.origin + ray.direction * t;
                        m_scaleStartT = mpp::length3v(hitPoint - m_pivotStartPos);
                    }
                } else {
                    float t{};
                    if (ProjectRayOntoAxis(m_transformAxis, ray, t)) m_scaleStartT = t;
                }
                break;
            }
            case TransformMode::Translate: {
                if (p_gizmoData->axis == TransformAxis::None) {
                    float t{};
                    if (IntersectPlane(GetViewPlaneNormal(view), m_pivotStartPos, ray, t)) {
                        m_dragStartPlaneHit = ray.origin + ray.direction * t;
                    }
                }
                break;
            }
        }

        isDragging = true;
    }

    mpp::vec3f TransformController::GetCameraPosition(const mpp::mat4f& view) const {
        return mpp::TranslateFromMat4(mpp::inverse(view));
    }

    void TransformController::ComputeNDC(float &x, float &y,float mouseX,float mouseY) const  {
        x =(mouseX/m_width)*2.0f - 1.0f;
        y = 1.0f - (mouseY/m_height)*2.0f;
    }
    mpp::vec2f TransformController::ComputePixelCoordinates(const mpp::vec4f& ndc) {
        return mpp::vec2f{(ndc.x + 1.0f )/2.0f  * m_width  , (1.0f - ndc.y)/ 2.0f * m_height};
    }


    bool TransformController::Apply(const mpp::mat4f &view, const mpp::mat4f &proj, float mouseX, float mouseY) {
        switch (p_gizmoData->mode) {
            // Apply()'s Translate case — branch on axis
            case TransformMode::Translate: {
                mpp::vec3f delta;
                if (p_gizmoData->axis == TransformAxis::None) {
                    if (!ContinueTranslateFree(view, proj, mouseX, mouseY, delta)) return false;
                } else {
                    float t;
                    if (!ContinueTranslate(view, proj, mouseX, mouseY, t)) return false;
                    delta = m_transformAxis * t;
                }

                for (auto& [entity, snapshot] : um_worldTransforms) {
                    mpp::vec3f newWorldPos = (p_gizmoData->axis == TransformAxis::None)
                        ? snapshot.worldPos + delta
                        : snapshot.worldPos + GetAxisFor(entity) * mpp::dot(delta, m_transformAxis);

                    mpp::mat4f invParentWorld = mpp::inverse(p_transformSystem->GetParentWorldTransform(entity));
                    mpp::vec4f newWorldPos4 = {newWorldPos.x, newWorldPos.y, newWorldPos.z, 1.0f};
                    mpp::vec3f localPos = (invParentWorld * newWorldPos4).xyz();
                    p_transformSystem->SetPosition(entity, localPos);
                }
                return true;
            }
            case TransformMode::Rotate: {
                mpp::quatf deltaQuat;
                CalculateAngle(mouseX,mouseY);
                if (!ContinueRotate(view, proj, mouseX, mouseY, deltaQuat)) return false;

                for (auto& [entity, snapshot] : um_worldTransforms) {
                    mpp::vec3f newWorldPos;

                    mpp::quatf newWorldRot;

                    switch (p_gizmoData->referenceFrame) {
                        case ReferenceFrame::World: {
                            // orbit around the shared multi-select pivot, delta expressed in world axes
                            mpp::vec3f offset = snapshot.worldPos - m_pivotStartPos;
                            mpp::vec3f rotatedOffset = mpp::RotateVector(deltaQuat, offset);
                            newWorldPos = m_pivotStartPos + rotatedOffset;
                            newWorldRot = deltaQuat * snapshot.worldRot; // pre-multiply: rotate in world frame
                            break;
                        }
                        case ReferenceFrame::Local: {
                            // spin each object about its own origin, delta expressed in its own axes
                            newWorldPos = snapshot.worldPos; // origin doesn't move
                            newWorldRot = snapshot.worldRot * deltaQuat; // post-multiply: rotate in local frame
                            break;
                        }
                    }

                    if (p_hierarchy->HasParent(entity)) {
                        mpp::quatf parentWorldRot = p_transformSystem->GetParentWorldRotation(entity);
                        mpp::quatf parentWorldRotInv = mpp::ConjugateQuat(parentWorldRot);

                        mpp::mat4f parentWorldMat = p_transformSystem->GetParentWorldTransform(entity);
                        mpp::vec3f parentWorldPos = mpp::TranslateFromMat4(parentWorldMat);
                        mpp::vec3f parentWorldScale = mpp::ScaleFromMat4(parentWorldMat);

                        mpp::vec3f rotatedOffset = mpp::RotateVector(parentWorldRotInv, newWorldPos - parentWorldPos);
                        mpp::vec3f newLocalPos = rotatedOffset / parentWorldScale; // component-wise divide

                        mpp::quatf newLocalRot = parentWorldRotInv * newWorldRot; // rotation is unaffected by scale

                        p_transformSystem->SetPosition(entity, newLocalPos);
                        p_transformSystem->SetRotation(entity, newLocalRot);
                    }
                    else {
                        p_transformSystem->SetPosition(entity,newWorldPos);
                        p_transformSystem->SetRotation(entity,newWorldRot);
                    }
                }
                return true;
            }
            case TransformMode::Scale: {
                mpp::vec3f deltaScale; // component-wise scale factor from the drag, e.g. (1.5, 1, 1)
                if (!ContinueScale(view, proj, mouseX, mouseY, deltaScale)) return false;

                for (auto& [entity, snapshot] : um_worldTransforms) {
                    mpp::vec3f newWorldPos;
                    mpp::vec3f newWorldScale;

                    switch (p_gizmoData->referenceFrame) {
                        case ReferenceFrame::World: {
                            // reposition relative to shared pivot, scaled along world axes
                            mpp::vec3f offset = snapshot.worldPos - m_pivotStartPos;
                            mpp::vec3f scaledOffset = offset * deltaScale; // component-wise
                            newWorldPos = m_pivotStartPos + scaledOffset;
                            newWorldScale = snapshot.worldScale * deltaScale; // component-wise
                            break;
                        }
                        case ReferenceFrame::Local: {
                            // scale in place along the object's own axes
                            newWorldPos = snapshot.worldPos;
                            newWorldScale = snapshot.worldScale * deltaScale; // component-wise
                            break;
                        }
                    }

                    // parent-relative conversion (position needs full T*R*S inverse;
                    // scale conversion is just component-wise divide by parent's world scale)
                    if (p_hierarchy->HasParent(entity)) {
                        mpp::quatf parentWorldRot = p_transformSystem->GetParentWorldRotation(entity);
                        mpp::quatf parentWorldRotInv = mpp::ConjugateQuat(parentWorldRot);

                        mpp::mat4f parentWorldMat = p_transformSystem->GetParentWorldTransform(entity);
                        mpp::vec3f parentWorldPos = mpp::TranslateFromMat4(parentWorldMat);
                        mpp::vec3f parentWorldScale = mpp::ScaleFromMat4(parentWorldMat);

                        mpp::vec3f rotatedOffset = mpp::RotateVector(parentWorldRotInv, newWorldPos - parentWorldPos);
                        mpp::vec3f newLocalPos = rotatedOffset / parentWorldScale;
                        mpp::vec3f newLocalScale = newWorldScale / parentWorldScale;

                        p_transformSystem->SetPosition(entity, newLocalPos);
                        p_transformSystem->SetScale(entity, newLocalScale);
                    } else {
                        p_transformSystem->SetPosition(entity, newWorldPos);
                        p_transformSystem->SetScale(entity, newWorldScale);
                    }
                }
                return true;
            }
        }
        return false;
    }


    void TransformController::End() {
        isDragging = false;
        p_gizmoData->axis =TransformAxis::None;
        um_worldTransforms.clear();
    }

    void TransformController::SetMode(const TransformMode &mode) {
        p_gizmoData->mode = mode;
    }

    TransformMode TransformController::GetMode() {
        return p_gizmoData->mode;
    }

    bool TransformController::ContinueTranslate(const mpp::mat4f &view, const mpp::mat4f &proj, float mouseX, float mouseY, float& outT) {
        Ray ray = GetMouseRay(view, proj, mouseX, mouseY);
        return ProjectRayOntoAxis(m_transformAxis, ray, outT);
    }

    bool TransformController::ContinueScale(const mpp::mat4f &view, const mpp::mat4f &proj, float mouseX, float mouseY, mpp::vec3f &outValue) {
        Ray ray = GetMouseRay(view, proj, mouseX, mouseY);

        if (p_gizmoData->axis == TransformAxis::None) {
            float t{};
            if (!IntersectPlane(GetViewPlaneNormal(view), m_pivotStartPos, ray, t)) return false;
            mpp::vec3f hitPoint = ray.origin + ray.direction * t;
            float currentLen = mpp::length3v(hitPoint - m_pivotStartPos);

            if (m_scaleStartT <= minDenom) return false;
            float multiplier = currentLen / m_scaleStartT;
            if (multiplier < 0.001f) multiplier = 0.001f;

            outValue = mpp::vec3f(multiplier, multiplier, multiplier);
            return true;
        }

        float t;
        if (!ProjectRayOntoAxis(m_transformAxis, ray, t)) return false;
        if (std::abs(m_scaleStartT) <= minDenom) return false;

        float multiplier = t / m_scaleStartT;
        if (std::abs(multiplier) < 0.001f) multiplier = multiplier < 0 ? -0.001f : 0.001f;

        outValue = mpp::vec3f(1.0f, 1.0f, 1.0f);
        switch (p_gizmoData->axis) {
            case TransformAxis::X: outValue.x = multiplier; break;
            case TransformAxis::Y: outValue.y = multiplier; break;
            case TransformAxis::Z: outValue.z = multiplier; break;
            default: break;
        }
        return true;
    }

    bool TransformController::ContinueRotate(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY, mpp::quatf& outDelta) {
        mpp::vec3f rotAxis;
        switch (p_gizmoData->axis) {
            case TransformAxis::X:
                rotAxis = {1.0f,0.0f,0.0f};
                break;
            case TransformAxis::Y:
                rotAxis = {0.0f,1.0f,0.0f};
                break;
            case TransformAxis::Z:
                rotAxis = {0.0f,0.0f,1.0f};
                break;
            default:
                mpp::mat4f invView = mpp::inverse(view);
                rotAxis = mpp::normalize(mpp::vec3Fromvec4(invView.col[2]));
                break;
        }
        float dot = mpp::dot(rotAxis, mpp::vec3f{m_pivotStartPos - GetCameraPosition(view)});
        float halfAngle{};
        if (dot < 0.0f) halfAngle = -1.0f * m_totalAngle / 2.0f;
        else { halfAngle = 1.0f * m_totalAngle / 2.0f; }
        float cosH = cosf(halfAngle);
        float sinH = sinf(halfAngle);
        outDelta = {cosH,rotAxis.x * sinH, rotAxis.y * sinH, rotAxis.z * sinH};
        return true;
    }
    bool TransformController::IntersectPlane(const mpp::vec3f& planeNormal, const mpp::vec3f& planePoint,const Ray& ray, float& outT) const {
        float denom = mpp::dot(planeNormal, ray.direction);
        if (std::abs(denom) <= minDenom) return false;
        outT = mpp::dot(planePoint - ray.origin, planeNormal) / denom;
        return true;
    }



    mpp::vec3f TransformController::ComputeMedianPos(const std::unordered_set<Entity>& selected) {
        mpp::vec3f sum;
        float size = static_cast<float>(selected.size());
        for (auto entity : selected) {
            mpp::mat4f worldTransform = p_transformSystem->GetWorldTransform(entity);
            mpp::vec3f worldPos = mpp::TranslateFromMat4(worldTransform);
            sum += worldPos;
        }
        return sum/size;
    }

    mpp::vec3f TransformController::GetAxisFor(Entity entity) {
        mpp::vec3f axisDir;
        switch (p_gizmoData->axis) {
            case TransformAxis::Z: axisDir = {0.0f, 0.0f, 1.0f}; break;
            case TransformAxis::X: axisDir = {1.0f, 0.0f, 0.0f}; break;
            case TransformAxis::Y: axisDir = {0.0f, 1.0f, 0.0f}; break;
            default: axisDir = {0.0f, 0.0f, 0.0f}; break; // None: no single axis — callers must branch before using this
        }
        if (p_gizmoData->referenceFrame == ReferenceFrame::Local) {
            axisDir = mpp::RotateVector(p_transformSystem->GetWorldRotation(entity), axisDir);
        }
        return axisDir;
    }

    mpp::vec3f TransformController::GetAxis() {
        return GetAxisFor(p_selectionManager->GetActiveSelected().value());
    }

    void TransformController::Cancel() {
        if (!isDragging) return;
        for (auto& [entity, snapshot] : um_worldTransforms) {
            mpp::mat4f invParentWorld = mpp::inverse(p_transformSystem->GetParentWorldTransform(entity));
            mpp::vec4f worldPos4 = {snapshot.worldPos.x, snapshot.worldPos.y, snapshot.worldPos.z, 1.0f};
            mpp::vec3f localPos = (invParentWorld * worldPos4).xyz();

            mpp::quatf parentWorldRot = p_transformSystem->GetParentWorldRotation(entity);
            mpp::quatf localRot = mpp::ConjugateQuat(parentWorldRot) * snapshot.worldRot;

            mpp::vec3f parentWorldScale = mpp::ScaleFromMat4(p_transformSystem->GetParentWorldTransform(entity));
            mpp::vec3f localScale = snapshot.worldScale / parentWorldScale;

            p_transformSystem->SetPosition(entity, localPos);
            p_transformSystem->SetRotation(entity, localRot);
            p_transformSystem->SetScale(entity, localScale);
        }
        End();
    }


    bool TransformController::ContinueTranslateFree(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY, mpp::vec3f& outDelta) {
        Ray ray = GetMouseRay(view, proj, mouseX, mouseY);
        float t{};
        if (!IntersectPlane(GetViewPlaneNormal(view), m_pivotStartPos, ray, t)) return false;
        mpp::vec3f hitPoint = ray.origin + ray.direction * t;
        outDelta = hitPoint - m_dragStartPlaneHit;
        return true;
    }

    void TransformController::EnterMode(TransformMode mode, const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) {
        if (isDragging) return;
        if (!p_selectionManager->GetActiveSelected().has_value()) return;
        p_gizmoData->mode = mode;
        p_gizmoData->axis = TransformAxis::None;
        p_gizmoData->referenceFrame = ReferenceFrame::World;
        Begin(view, proj, mouseX, mouseY);
    }


    void TransformController::HandleAxisKey(TransformAxis axis, const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) {
        if (p_gizmoData->axis == axis) {
            ToggleReferenceFrame(p_gizmoData); // reuse the free function from transformData.hpp
        } else {
            p_gizmoData->axis = axis;
            p_gizmoData->referenceFrame = ReferenceFrame::World;
        }
        m_transformAxis = GetAxis();
        RebaseDragStart(view, proj, mouseX, mouseY);
    }

    void TransformController::RebaseDragStart(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) {
        Ray ray = GetMouseRay(view, proj, mouseX, mouseY);
        if (p_gizmoData->mode == TransformMode::Rotate) {
            float t{};
            if (IntersectPlane(m_transformAxis, m_pivotStartPos, ray, t)) {
                m_dragStartRadial = ray.origin + ray.direction * t - m_pivotStartPos;
            }
        } else if (p_gizmoData->mode == TransformMode::Scale) {
            float t{};
            if (ProjectRayOntoAxis(m_transformAxis, ray, t)) m_scaleStartT = t;
        }
    }



    Ray TransformController::GetMouseRay(const mpp::mat4f& view, const mpp::mat4f& proj, float mouseX, float mouseY) const {
        float ndcX{}, ndcY{};
        ComputeNDC(ndcX, ndcY, mouseX + m_screenCorrection.x, mouseY + m_screenCorrection.y);
        return ScreenToRay(ndcX, ndcY, view, proj);
    }

    mpp::vec3f TransformController::GetViewPlaneNormal(const mpp::mat4f& view) const {
        return mpp::normalize(m_pivotStartPos - GetCameraPosition(view));
    }

    mpp::vec3f TransformController::GetRotateNormal(const mpp::mat4f& view) const {
        return (p_gizmoData->axis == TransformAxis::None) ? GetViewPlaneNormal(view) : m_transformAxis;
    }

    bool TransformController::ProjectRayOntoAxis(const mpp::vec3f& axisDir, const Ray& ray, float& outT) const {
        mpp::vec3f w0 = m_pivotStartPos - ray.origin;
        float b = mpp::dot(axisDir, ray.direction);
        float d = mpp::dot(axisDir, w0);
        float e = mpp::dot(ray.direction, w0);
        float denom = 1 - b * b;
        if (denom <= minDenom) return false;
        outT = (b * e - d) / denom;
        return true;
    }
    void TransformController::AddScreenCorrection(const mpp::vec2f& delta) {
        m_screenCorrection += delta;
    }

    void TransformController::CalculateAngle(float mouseX, float mouseY)  {
        m_totalAngle += atan2f(m_prevVec.x * mouseY - m_prevVec.y * mouseX , m_prevVec.x * mouseX + m_prevVec.y * mouseY);
        m_prevVec = {mouseX,mouseY};
    }
}