#include "editor/ui/ui.hpp"
#include "imgui_internal.h"
#include "core/window/window.hpp"
#include "scene/scene.hpp"
#include "core/system/hierarchy/hierarchy.hpp"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "core/system/transform/transform.hpp"
#include "editor/gizmo/transformData.hpp"
#include "render/core/renderer.hpp"
#include "core/input/input.hpp"
#include "../../../include/core/ops/entityOps.hpp"
#include "core/ops/lightOps.hpp"
#include "core/system/mesh/mesh.hpp"
#include "editor/inputAction/inputAction.hpp"
#include "editor/selector/selectionManager.hpp"
#include "editor/dialog/filePicker.hpp"
#include "core/project/projectPath.hpp"
#include "core/ops/primitiveOps.hpp"
#include "core/ops/modelOps.hpp"
#include "editor/ui/shaderEditor.hpp"
#include "editor/ui/areaPanel.hpp"
namespace gill {
    void UIManager::Init(Window* window,Scene* scene,TransformSystem* transformSystem, Hierarchy* hierarchy,TransformData* gizmoData,Renderer* renderer,MeshSystem* meshSystem,MaterialSystem* materialSystem,EditorInputMap* editorInputMap,SelectionManager* selectionManager,Input* input,ProjectPaths* projectPaths) {
        ImGui::CreateContext();
        p_io_ptr = &ImGui::GetIO(); (void)p_io_ptr;
        p_io_ptr->ConfigFlags |= ImGuiConfigFlags_DockingEnable; //Enable Docking
        p_io_ptr->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        p_io_ptr->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
        p_io_ptr->ConfigWindowsMoveFromTitleBarOnly = true;   // otherwise dragging inside the viewport moves a floating window
        ApplyEditorTheme();
        m_ctx.p_input = input;
        m_ctx.p_hierarchy = hierarchy;
        m_ctx.p_editorInputMap = editorInputMap;
        m_ctx.p_gizmoData = gizmoData;
        m_ctx.p_materialSystem =  materialSystem;
        m_ctx.p_meshSystem = meshSystem;
        m_ctx.p_renderer = renderer;
        m_ctx.p_transformSystem = transformSystem;
        m_ctx.p_selectionManager = selectionManager;
        m_ctx.p_scene = scene;
        m_ctx.p_projectPaths = projectPaths;

        ImGui_ImplOpenGL3_Init("#version 330");
        ImGui_ImplGlfw_InitForOpenGL(window->GetWindow(),true);
        RegisterBuiltinComponents(m_registry);
        m_ctx.p_componentRegistry = &m_registry;
        v_panels.emplace_back(std::make_unique<PropertiesPanel>(m_ctx));
        v_panels.emplace_back(std::make_unique<HierarchyPanel>(m_ctx));
        v_panels.emplace_back(std::make_unique<GizmoPanel>(m_ctx));
        v_panels.emplace_back(std::make_unique<AreaPanel>(m_ctx, 1, EditorType::Viewport3D,   &m_viewportFb, &m_viewportInfo));
        v_panels.emplace_back(std::make_unique<AreaPanel>(m_ctx, 2, EditorType::ShaderEditor, &m_viewportFb, &m_viewportInfo));
    }

    void UIManager::BeginFrame() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void UIManager::EndFrame() {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }




    void UIManager::RenderAddMenu() {
        if (ImGui::BeginMainMenuBar()) {

            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Save", "Ctrl+S")) p_saveRequested->Fire();
                if (ImGui::MenuItem("Close Project"))  p_closeRequested->Fire();
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Window")) {
                if (ImGui::MenuItem("Reset Layout")) ResetLayout();
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Add")) {
                if (ImGui::MenuItem("Cube"))   m_ctx.p_selectionManager->SetSelected(SpawnPrimitive(m_ctx,PrimitiveType::Cube,m_primitiveData));
                if (ImGui::MenuItem("Sphere")) m_ctx.p_selectionManager->SetSelected(SpawnPrimitive(m_ctx,PrimitiveType::Sphere,m_primitiveData));
                if (ImGui::MenuItem("Plane"))  m_ctx.p_selectionManager->SetSelected(SpawnPrimitive(m_ctx,PrimitiveType::Plane,m_primitiveData));
                if (ImGui::MenuItem("Cylinder")) m_ctx.p_selectionManager->SetSelected(SpawnPrimitive(m_ctx,PrimitiveType::Cylinder,m_primitiveData));
                if (ImGui::MenuItem("Cone")) m_ctx.p_selectionManager->SetSelected(SpawnPrimitive(m_ctx,PrimitiveType::Cone,m_primitiveData));
                if (ImGui::MenuItem("Empty")) m_ctx.p_selectionManager->SetSelected(SpawnEmpty(m_ctx));
                if (ImGui::MenuItem("Light")) m_ctx.p_selectionManager->SetSelected(SpawnLight(m_ctx));
                if (ImGui::MenuItem("Mesh from model file...")) {
                    if (auto picked = FilePicker::PickModelFile()) {
                        std::string err;
                        if (auto e = SpawnModelMesh(m_ctx, *picked, err)) m_ctx.p_selectionManager->SetSelected(*e);
                        else std::fprintf(stderr, "Import failed: %s\n", err.c_str());
                    }
                }
                if (ImGui::MenuItem("Model (.glb, full hierarchy)...")) {
                    if (auto picked = FilePicker::PickModelFile()) {
                        std::string err;
                        if (auto e = InstantiateModel(m_ctx, *picked, err)) m_ctx.p_selectionManager->SetSelected(*e);
                        else std::fprintf(stderr, "Import failed: %s\n", err.c_str());
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }
    }


    void UIManager::Shutdown() {
        v_panels.clear();
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }



    bool UIManager::WantCaptureMouse() {
        return p_io_ptr->WantCaptureMouse && !m_viewportInfo.hovered;
    }


    void GizmoPanel::Draw() {
        ImGui::Begin("Gizmo");

        const char* modeLabel = m_ctx.p_gizmoData->mode == TransformMode::Translate ? "Translate"
                               : m_ctx.p_gizmoData->mode == TransformMode::Rotate ? "Rotate" : "Scale";
        if (ImGui::Button(modeLabel, ImVec2{80, 20})) {
            SwitchMode(m_ctx.p_gizmoData);
        }

        ImGui::SameLine();

        const char* frameLabel = m_ctx.p_gizmoData->referenceFrame == ReferenceFrame::Local ? "Local" : "World";
        if (ImGui::Button(frameLabel, ImVec2{80, 20})) {
            ToggleReferenceFrame(m_ctx.p_gizmoData);
        }

        ImGui::End();
    }

    void PropertiesPanel::Draw(){
        ImGui::Begin("Properties");
        if (!m_ctx.p_selectionManager->GetActiveSelected().has_value()) { ImGui::End(); return; }
        Entity entity = m_ctx.p_selectionManager->GetActiveSelected().value();
        ImGui::Text("Entity: %u", entity);
        ImGui::NewLine();
        comp::TransformComponent transform = m_ctx.p_transformSystem->GetTransform(entity); // local copy, read-only source

        mpp::vec3f pos = transform.position;
        if (ImGui::InputFloat3("Position", &pos.x)) {
            m_ctx.p_transformSystem->SetPosition(entity, pos);
        }

        mpp::vec3f euler = mpp::QuatToEulerAngles(transform.rotation);
        if (ImGui::InputFloat3("Rotation", &euler.x)) {
            m_ctx.p_transformSystem->SetRotation(entity, mpp::QuatFromEulerAngles(euler));
        }

        mpp::vec3f scale = transform.scale;
        if (ImGui::InputFloat3("Scale", &scale.x)) {
            m_ctx.p_transformSystem->SetScale(entity, scale);
        }
        const ComponentDescriptor* toRemove = nullptr;
        bool changed = false;

        for (const auto& d : m_ctx.p_componentRegistry->All()) {
            if (!d.Has(m_ctx, entity)) continue;
            bool keep = true;
            bool open = d.Remove ? ImGui::CollapsingHeader(d.name, &keep, ImGuiTreeNodeFlags_DefaultOpen)
                                 : ImGui::CollapsingHeader(d.name, ImGuiTreeNodeFlags_DefaultOpen);
            if (!keep) toRemove = &d;
            if (open) changed |= d.DrawInspector(m_ctx, entity);
        }
        if (toRemove) { toRemove->Remove(m_ctx, entity); changed = true; }
        // if (changed) fire  dirty event here

        if (ImGui::Button("Add Component")) ImGui::OpenPopup("add_component");
        if (ImGui::BeginPopup("add_component")) {
            for (const auto& d : m_ctx.p_componentRegistry->All()) {
                if (d.Has(m_ctx, entity)) continue;
                const ComponentDescriptor* req = d.requires_ ? m_ctx.p_componentRegistry->Find(d.requires_) : nullptr;
                const bool blocked = req && !req->Has(m_ctx, entity);
                ImGui::BeginDisabled(blocked);
                d.DrawAddMenu(m_ctx, entity);
                ImGui::EndDisabled();
            }
            ImGui::EndPopup();
        }
        ImGui::End();
    }


    void HierarchyPanel::Draw() {
        std::vector<Entity> liveEntities = m_ctx.p_scene->GetLivingEntities();
        if (ImGui::Begin("Hierarchy")) {
            for (uint32_t entity : liveEntities) {
                std::optional<Entity> parent = m_ctx.p_hierarchy->TryGetParent(entity);
                if (!parent.has_value()) {
                    DrawEntityNode(entity);
                }
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Selectable("##DropToRootTarget", false, ImGuiSelectableFlags_DontClosePopups, ImGui::GetContentRegionAvail());
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
                    Entity draggedEntity = *(Entity*)payload->Data;
                    m_ctx.p_hierarchy->Unparent(draggedEntity);
                    m_ctx.p_transformSystem->MarkDirty(draggedEntity);
                }
                ImGui::EndDragDropTarget();
            }
        }
        if (!m_pendingDelete.empty()) {
            std::vector<Entity> toDelete = std::move(m_pendingDelete);
            m_pendingDelete.clear();
            ApplyDeletion(toDelete);
            m_ctx.p_selectionManager->ClearSelection();
            m_renaming.reset();
        }

        ImGui::End();
    }

    void HierarchyPanel::DrawEntityNode(Entity entity) {
        // ImGui only scopes IDs per tree node while the node is open. Closed siblings (every leaf)
        // would share the "##nodeContext" popup ID, so one right-click opened the popup for all of
        // them and Rename/Delete/selection hit the wrong entity.
        ImGui::PushID(static_cast<int>(entity));
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
        if (m_ctx.p_selectionManager->GetActiveSelected().has_value() && m_ctx.p_selectionManager->GetActiveSelected().value() == entity) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }
        std::string title;
        if (auto* n = m_ctx.p_scene->TryGetComponent<comp::NameComponent>(entity); n && !n->name.empty())
        {title = n->name;}
        else
        {title = "Entity " + std::to_string(entity);}

        std::vector children = m_ctx.p_hierarchy->GetChild(entity);

        const bool renaming = m_renaming && *m_renaming == entity;
        const char* label = renaming ? "##node" : title.c_str();
        bool isNodeOpen = ImGui::TreeNodeEx((void*)(intptr_t)entity, flags, "%s", label);
        if (ImGui::IsItemClicked()) {
            if (m_ctx.p_input->IsShiftHeld()) {
                m_ctx.p_selectionManager->ToggleSelection(entity);
            }
            else {
                m_ctx.p_selectionManager->SetSelected(entity);
            }
        }
        if (ImGui::BeginDragDropSource()) {
            ImGui::SetDragDropPayload("ENTITY_DRAG", &entity, sizeof(Entity));
            ImGui::Text("%s", title.c_str());  // optional: shows a small preview label while dragging
            ImGui::EndDragDropSource();
        }


        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG"))
            {
                Entity draggedEntity = *(Entity*)payload->Data;
                m_ctx.p_hierarchy->SetParent(draggedEntity, entity);
                m_ctx.p_transformSystem->MarkDirty(draggedEntity);
            }
            ImGui::EndDragDropTarget();
        }
        if (ImGui::BeginPopupContextItem("##nodeContext")) {
            if (ImGui::IsWindowAppearing()) {
                // right-click doesn't select by default, so select it here
                m_ctx.p_selectionManager->SetSelected(entity);
            }
            if (ImGui::MenuItem("Rename", "F2")) {
                m_renaming = entity;
                std::snprintf(m_renameBuf, sizeof(m_renameBuf), "%s", title.c_str());
                m_focusRename = true;
            }
            if (ImGui::MenuItem("Delete", "Del")) {
                const auto& sel = m_ctx.p_selectionManager->GetAllSelected();
                if (sel.contains(entity)) m_pendingDelete.assign(sel.begin(), sel.end());   // delete the whole selection
                else                      m_pendingDelete = { entity };
            }
            ImGui::EndPopup();
        }
        if (renaming) {
            ImGui::SameLine();
            ImGui::PushID((int)entity);
            if (m_focusRename) { ImGui::SetKeyboardFocusHere(); m_focusRename = false; }

            bool enter = ImGui::InputText("##rename", m_renameBuf, sizeof(m_renameBuf),
                             ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (enter) {
                CommitRename(entity);
                m_renaming.reset();
            } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                m_renaming.reset();
            } else if (ImGui::IsItemDeactivated()) {
                CommitRename(entity);
                m_renaming.reset();
            }
            ImGui::PopID();
        }
        if (isNodeOpen) {

            for (uint32_t i = 0; i < children.size(); i++) {
                DrawEntityNode(children[i]);
            }

            ImGui::TreePop();
        }
        ImGui::PopID();
    }


    void HierarchyPanel::CommitRename(Entity entity) {
        std::string name = m_renameBuf;
        // trim leading/trailing spaces
        name.erase(0, name.find_first_not_of(' '));
        name.erase(name.find_last_not_of(' ') + 1);
        if (name.empty()) return;                       // keep the old name

        if (auto* n = m_ctx.p_scene->TryGetComponent<comp::NameComponent>(entity))
            n->name = std::move(name);
        else
            m_ctx.p_scene->InsertComponent(entity, comp::NameComponent{ std::move(name) });
        // set the dirty flag here
    }


    void UIManager::RenderPrimitiveOp() {
        auto selected = m_ctx.p_selectionManager->GetActiveSelected();
        if (!selected.has_value()) return;
        Entity entity = *selected;

        comp::PrimitiveComponent* prim = m_ctx.p_scene->TryGetComponent<comp::PrimitiveComponent>(entity);
        if (prim == nullptr) return;
        if (prim->type == PrimitiveType::Cube || prim->type == PrimitiveType::Plane) return;

        bool changed = false;
        ImGui::Begin("Primitive Properties");
        changed |= ImGui::DragInt("Segments", &prim->segments, 1, 3, 128);
        if (prim->type == PrimitiveType::Sphere)
            changed |= ImGui::DragInt("Rings", &prim->rings, 1, 2, 128);
        else
            changed |= ImGui::DragFloat("Height", &prim->height, 0.01f, 0.01f, 100.0f);
        changed |= ImGui::DragFloat("Radius", &prim->radius, 0.01f, 0.01f, 100.0f);
        ImGui::End();

        if (changed) RegeneratePrimitive(m_ctx, entity);
    }



    void UIManager::DrawDockspace(Scene *scene) {
        return;
    }

    void UIManager::BuildDefaultLayout(ImGuiID dockspace) {
        bool build = m_layoutRequested;
        if (!m_layoutChecked) {
            m_layoutChecked = true;
            // First launch: imgui.ini has no entry for the area windows yet. A saved layout,
            // even a deliberately floating one, is left alone.
            if (!ImGui::FindWindowSettingsByID(ImHashStr("###area1"))) build = true;
        }
        if (!build) return;
        m_layoutRequested = false;

        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::DockBuilderRemoveNode(dockspace);               // also undocks every window
        ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
        ImGui::DockBuilderSetNodeSize(dockspace, vp->WorkSize);

        ImGuiID center = dockspace;
        ImGuiID left        = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left,  0.18f, nullptr, &center);
        ImGuiID right       = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.24f, nullptr, &center);
        ImGuiID rightBottom = ImGui::DockBuilderSplitNode(right,  ImGuiDir_Down,  0.30f, nullptr, &right);
        ImGuiID bottom      = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down,  0.35f, nullptr, &center);

        ImGui::DockBuilderDockWindow("Hierarchy",  left);
        ImGui::DockBuilderDockWindow("Properties", right);
        ImGui::DockBuilderDockWindow("Gizmo",      rightBottom);
        ImGui::DockBuilderDockWindow("###area1",   center);    // 3D viewport
        ImGui::DockBuilderDockWindow("###area2",   bottom);    // shader editor
        ImGui::DockBuilderFinish(dockspace);
    }

    void UIManager::RenderPanels() {
        const ImGuiID dockspace = ImGui::DockSpaceOverViewport(0,ImGui::GetMainViewport(),ImGuiDockNodeFlags_PassthruCentralNode);
        BuildDefaultLayout(dockspace);
        m_viewportInfo.visible = false;
        m_viewportInfo.hovered = false;
        for (auto& panel : v_panels) {
            panel->Draw();
        }
    }

    void UIManager::RenderViewportMode() {
        if (m_ctx.p_editorInputMap->IsActionPressed(EditorAction::ToggleViewportMode)){
            ImGui::OpenPopup("ViewportModePopup");
            ImGui::SetNextWindowPos(ImGui::GetMousePos());
        }

        if (ImGui::BeginPopup("ViewportModePopup")) {
            if (ImGui::MenuItem("Solid"))    m_ctx.p_renderer->SetViewportMode(ViewportMode::Solid);
            if (ImGui::MenuItem("Textured")) m_ctx.p_renderer->SetViewportMode(ViewportMode::Textured);
            if (ImGui::MenuItem("Rendered")) m_ctx.p_renderer->SetViewportMode(ViewportMode::Rendered);
            ImGui::EndPopup();
        }
    }

    void UIManager::SetFileEvents(EventDelegate<> *save, EventDelegate<> *close) {
        p_saveRequested = save;
        p_closeRequested = close;
    }


    void UIManager::ApplyEditorTheme() {
        ImGui::StyleColorsDark();
        ImGuiStyle& s = ImGui::GetStyle();
        s.FrameRounding = 4.0f;
        s.WindowRounding = 4.0f;
        s.WindowPadding = ImVec2(8, 8);
        s.FramePadding = ImVec2(6, 4);
        ImVec4* c = s.Colors;
        c[ImGuiCol_WindowBg]      = ImVec4(0.11f, 0.11f, 0.12f, 1.0f);
        c[ImGuiCol_Header]        = ImVec4(0.255f, 0.671f, 0.365f, 1.0f);
        c[ImGuiCol_HeaderHovered] = ImVec4(00.455f, 0.769f, 0.463f, 1.0f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.455f, 0.769f, 0.463f, 1.0f);
        c[ImGuiCol_Button]        = ImVec4(0.20f, 0.20f, 0.22f, 1.0f);
        c[ImGuiCol_FrameBg]       = ImVec4(0.16f, 0.16f, 0.18f, 1.0f);
        c[ImGuiCol_TitleBg]       = ImVec4(0.0f, 0.729f, 0.40f, 1.0f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.0f, 0.729f, 0.80f, 1.0f);
        c[ImGuiCol_Tab] = ImVec4(0.0f, 0.729f, 0.40f, 1.0f);
        c[ImGuiCol_TabSelected]          = ImVec4(0.0f, 0.729f, 0.40f, 1.0f);
        c[ImGuiCol_TabDimmed]            = ImVec4(0.0f, 0.729f, 0.40f, 1.0f);  // inactive tab in an unfocused dock
        c[ImGuiCol_TabDimmedSelected]    = ImVec4(0.0f, 0.729f, 0.40f, 1.0f);  // active tab in an unfocused dock
    }




    void HierarchyPanel::ApplyDeletion(const std::vector<Entity>& entities) {
        std::unordered_set<Entity> pendingSet(entities.begin(), entities.end());
        std::vector<Entity> deletionRoots;

        for (Entity e : entities) {
            bool hasPendingAncestor = false;
            auto parent = m_ctx.p_hierarchy->TryGetParent(e);

            while (parent.has_value()) {
                if (pendingSet.contains(*parent)) {
                    hasPendingAncestor = true;
                    break;
                }

                parent = m_ctx.p_hierarchy->TryGetParent(*parent);
            }

            if (!hasPendingAncestor) {
                deletionRoots.push_back(e);
            }
        }

        for (Entity root : deletionRoots) {
            DestroyEntityTree(m_ctx, root);
        }
    }
}