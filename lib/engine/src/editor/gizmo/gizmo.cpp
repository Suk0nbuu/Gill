#include "editor/gizmo/gizmo.hpp"
#include "core/debug/error.hpp"
#include <iostream>
#include <ostream>
#include "core/system/transform/transform.hpp"
#include "glad/gl.h"
#include "core/input/input.hpp"
#include "io/obj/obj.hpp"
#include "scene/scene.hpp"
#include "render/shader/shader.hpp"
#include "editor/core/fboScope.hpp"
#include <algorithm>
#include <iostream>
#include "editor/selector/selectionManager.hpp"
namespace gill {
    void Gizmo::Init(unsigned int width,unsigned int height,TransformData* gizmoData,TransformSystem* transformSystem,SelectionManager* selectionManager) {
        glEnable(GL_PROGRAM_POINT_SIZE);
        glGenVertexArrays(1, &m_originVAO);
        glBindVertexArray(m_originVAO);
        glGenBuffers(1, &m_originVBO);
        glBindBuffer(GL_ARRAY_BUFFER, m_originVBO);
        float origin[3] = {0.0f, 0.0f, 0.0f};
        glBufferData(GL_ARRAY_BUFFER, sizeof(origin), &origin[0], GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        p_transformSystem = transformSystem;
        p_gizmoData = gizmoData;
        p_selectionManager = selectionManager;
        up_gizmoShader = std::make_unique<Shader>("asset/shader/gizmo/gizmoShader/gizmoVert.glsl", "asset/shader/gizmo/gizmoShader/gizmoFrag.glsl");
        up_gizmoShaderID = std::make_unique<Shader>("asset/shader/gizmo/gizmoShaderID/gizmoVertID.glsl","asset/shader/gizmo/gizmoShaderID/gizmoFragID.glsl");
        up_translateMesh = std::make_unique<Mesh>(LoadOBJ("asset/mesh/core/gizmo/GizmoTranslate.obj"));
        up_rotateMesh = std::make_unique<Mesh>(LoadOBJ("asset/mesh/core/gizmo/GizmoRotate.obj"));
        up_scaleMesh = std::make_unique<Mesh>(LoadOBJ("asset/mesh/core/gizmo/GizmoScale.obj"));
        up_planeMesh = std::make_unique<Mesh>(LoadOBJ("asset/mesh/core/gizmo/GizmoPlane.obj"));
    }



    void Gizmo::Render(Scene* scene,const mpp::vec3f& gizmoPosition, const mpp::vec3f& cameraPos) {
        up_gizmoShader->Use();



        glDisable(GL_DEPTH_TEST);
        float distance = mpp::length3v(cameraPos - gizmoPosition);
        float scale = distance * 0.08f;
        mpp::mat4f rotY;
        mpp::mat4f rotX;
        mpp::mat4f rotZ;
        auto entity = p_selectionManager->GetActiveSelected();
        ComputeAxisRotations(entity.value(), rotX, rotY, rotZ);

        mpp::vec3f xColor = (em_highlightedAxis == TransformAxis::X) ? mpp::vec3f(1.0f,1.0f,0.0f) : mpp::vec3f(0.8f,0.0f,0.0f);
        DrawAxis(gizmoPosition, rotX, xColor, scale);

        mpp::vec3f yColor = (em_highlightedAxis == TransformAxis::Y) ? mpp::vec3f(0.0f,1.0f,1.0f) : mpp::vec3f(0.0f,0.8f,0.0f);
        DrawAxis(gizmoPosition, rotY, yColor, scale);
        mpp::vec3f zColor = (em_highlightedAxis == TransformAxis::Z) ? mpp::vec3f(1.0f,0.0f,1.0f) : mpp::vec3f(0.0f,0.0f,0.8f);
        DrawAxis(gizmoPosition, rotZ, zColor, scale);


        glEnable(GL_DEPTH_TEST);
    }



    void Gizmo::DrawAxis(const mpp::vec3f &gizmoPosition, const mpp::mat4f &axisRotation, const mpp::vec3f &color, float scale) {
        up_gizmoShader->SetVec3f("axisColor", color);
        mpp::mat4f identity;
        Mesh* drawMesh = nullptr;
        if (p_gizmoData->mode == TransformMode::Translate){drawMesh = up_translateMesh.get();}
        else if (p_gizmoData->mode == TransformMode::Rotate){drawMesh = up_rotateMesh.get();}
        else if (p_gizmoData->mode == TransformMode::Scale){drawMesh = up_scaleMesh.get();}
        mpp::mat4f meshModel = mpp::translate(identity, gizmoPosition);
        meshModel = meshModel * axisRotation;
        if (p_gizmoData->mode != TransformMode::Rotate)
        {
            meshModel = mpp::translate(meshModel, {0.0f, m_AxisHeight * 0.4f * scale, 0.0f});
            meshModel = meshModel = mpp::scale(meshModel, {scale, scale, scale});

        }
        else{
            meshModel = meshModel = mpp::scale(meshModel, {scale, scale, scale});
        }

        up_gizmoShader->SetMat4f("model", meshModel);
        drawMesh->Draw();
    }

    void Gizmo::RenderIDs(const mpp::vec3f &gizmoPosition, const mpp::vec3f &cameraPos) {
        FboScope scope;                                  // restores the caller's FBO and viewport
        up_gizmoShaderID->Use();


        glDisable(GL_DEPTH_TEST);

        float distance = mpp::length3v(cameraPos - gizmoPosition);
        float scale = distance * 0.08f;

        mpp::mat4f rotY;
        mpp::mat4f rotX;
        mpp::mat4f rotZ;

        auto entity = p_selectionManager->GetActiveSelected();
        ComputeAxisRotations(entity.value(), rotX, rotY, rotZ);
        editor::Type type = editor::Type::Gizmo;
        TransformAxis axis = TransformAxis::X;


        uint32_t indices[3];

        for (size_t i = 0; i < (sizeof(indices)/ 3) - 1; i++) {
            indices[i] = editor::Encode(type,static_cast<uint32_t>(axis + i));
        }

        DrawAxisID(gizmoPosition, rotX, scale,static_cast<int>(indices[0]));
        DrawAxisID(gizmoPosition, rotY,  scale,static_cast<int>(indices[1]));
        DrawAxisID(gizmoPosition, rotZ,  scale,static_cast<int>(indices[2]));

        glEnable(GL_DEPTH_TEST);
    }

    void Gizmo::DrawAxisID(const mpp::vec3f &gizmoPosition, const mpp::mat4f &axisRotation, float scale, unsigned int ID) {
        up_gizmoShaderID->SetUInt("GizmoAxis",ID);
        mpp::mat4f identity;
        Mesh* drawMesh = nullptr;
        if (p_gizmoData->mode == TransformMode::Translate){drawMesh = up_translateMesh.get();}
        else if (p_gizmoData->mode == TransformMode::Rotate){drawMesh = up_rotateMesh.get();}
        else if (p_gizmoData->mode == TransformMode::Scale){drawMesh = up_scaleMesh.get();}
        mpp::mat4f axisModel = mpp::translate(identity, gizmoPosition);
        axisModel = axisModel * axisRotation;
        if (p_gizmoData->mode != TransformMode::Rotate)
        {
            axisModel = mpp::translate(axisModel, {0.0f, m_AxisHeight * 0.4f * scale, 0.0f});
            axisModel = axisModel = mpp::scale(axisModel, {scale, scale, scale});

        }
        else{
            axisModel = axisModel = mpp::scale(axisModel, {scale, scale, scale});
        }
        up_gizmoShaderID->SetMat4f("model", axisModel);
        drawMesh->Draw();

    }




    /*
    void Gizmo::UpdateHighlight(int x, int y, TransformAxis dragAxis, bool isDragging)  {
        if (isDragging) {
            em_highlightedAxis = dragAxis;
        }
        else {
            em_highlightedAxis = ReadAxisAt(x,y);
        }
    }*/
    Gizmo::~Gizmo() = default;

    void Gizmo::ComputeAxisRotations(Entity entity, mpp::mat4f& outRotX, mpp::mat4f& outRotY, mpp::mat4f& outRotZ) const {
        mpp::quatf worldRot = (p_gizmoData->referenceFrame == ReferenceFrame::Local)
            ? p_transformSystem->GetWorldRotation(entity)
            : mpp::quatf{};
        mpp::mat4f worldRotMat = mpp::QuatToMat4(worldRot);

        if (p_gizmoData->mode != TransformMode::Rotate) {
            outRotY = worldRotMat * mpp::EulerAnglesRotation<float>({0.0f, 90.0f, 0.0f});
            outRotX = worldRotMat * mpp::EulerAnglesRotation<float>({0.0f, 0.0f, -90.0f});
            outRotZ = worldRotMat * mpp::EulerAnglesRotation<float>({90.0f, 0.0f, 0.0f});
        } else {
            outRotZ = worldRotMat * mpp::EulerAnglesRotation<float>({0.0f, 90.0f, 0.0f});
            outRotY = worldRotMat * mpp::EulerAnglesRotation<float>({0.0f, 0.0f, -90.0f});
            outRotX = worldRotMat * mpp::EulerAnglesRotation<float>({90.0f, 0.0f, 0.0f});
        }
    }

    void Gizmo::DrawOriginMarker(const mpp::vec3f& gizmoPosition) {
        up_gizmoShader->Use();
        up_gizmoShader->SetVec3f("axisColor", mpp::vec3f(1.0f, 1.0f, 1.0f));

        mpp::mat4f model = mpp::translate(mpp::mat4f(), gizmoPosition);
        up_gizmoShader->SetMat4f("model", model);

        bool depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
        glDisable(GL_DEPTH_TEST);

        glBindVertexArray(m_originVAO);
        glPointSize(20.0f);
        glDrawArrays(GL_POINTS, 0, 1);

        if (depthWasEnabled) glEnable(GL_DEPTH_TEST);  // restore whatever state it found
    }

    TransformAxis Gizmo::ReadAxisFrom(editor::Pixel pixel) {
        return static_cast<TransformAxis>(pixel.payload);
    }
}