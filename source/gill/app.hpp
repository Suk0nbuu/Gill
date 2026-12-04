#pragma once
#include <memory>
#include <optional>
#include <string>
#include "mathpp.hpp"
#include "../../launcher/include/project/project.hpp"
namespace gill {
    class Engine;
    class Editor;
    class Camera;
    class Window;
    class Scene;
    class Input;

    class App {
    public:
        App();
        ~App();
        bool Init(unsigned int width, unsigned int height);
        void Run();
        void Shutdown();

    private:
        float m_width{};
        float m_height{};
        std::string title = "Gill";

        std::unique_ptr<Window> up_window;
        std::optional<Project> m_project;
        std::unique_ptr<Input>  up_input;
        std::unique_ptr<Camera> up_camera;
        std::unique_ptr<Scene>  up_scene;
        std::unique_ptr<Engine> up_engine;
        std::unique_ptr<Editor> up_editor;
        mpp::mat4f m_projection;
        void UpdateProjection(float aspect);
        bool LoadScene(std::string& error);
        void SaveScene();
        bool m_dirty = false;
        std::string m_errorPopup;
        bool m_closeRequested = false;
        float m_aspect;
        float m_deltaTime;
        float m_lastFrame;

    };
}