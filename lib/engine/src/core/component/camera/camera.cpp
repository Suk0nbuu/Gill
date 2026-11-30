#include "core/component/camera/camera.hpp"
#include "core/input/input.hpp"
#include <cmath>
namespace gill {
    //  FreeCamera
    void FreeCamera::Update(Input* input, float deltaTime, const mpp::vec3f&, bool suppressLook) {
        mpp::vec2f delta = input->GetMouseDelta();
        mpp::vec2f scroll;
        input->GetScroll(scroll);
        const bool looking = !suppressLook && input->IsMouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE);

        if (!suppressLook) {
            m_speed += scroll.y * m_speedSens;
            m_speed = mpp::clamp(m_speed, m_minSpeed, m_maxSpeed);
        }
        if (looking) {
            m_yaw += delta.x * m_sens;
            m_pitch -= delta.y * m_sens;
            m_pitch = mpp::clamp(m_pitch, -89.9f, 89.9f);
        }


        if (input->IsMouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE)) {
            m_yaw += delta.x * m_sens;
            m_pitch -= delta.y * m_sens;
            m_pitch = mpp::clamp(m_pitch, -89.9f, 89.9f);
        }

        mpp::vec3f front;
        front.x = cos(mpp::to_radians(m_yaw)) * cos(mpp::to_radians(m_pitch));
        front.y = sin(mpp::to_radians(m_pitch));
        front.z = sin(mpp::to_radians(m_yaw)) * cos(mpp::to_radians(m_pitch));
        m_camFront = mpp::normalize(front);
        if (!suppressLook) {
            if (input->IsKeyDown(GLFW_KEY_W)) {m_position += m_camFront * m_speed * deltaTime;}
            if (input->IsKeyDown(GLFW_KEY_S)) {m_position -= m_camFront * m_speed * deltaTime;}
            if (input->IsKeyDown(GLFW_KEY_A)) {m_position -= mpp::normalize(mpp::cross(m_camFront, {0.0f, 1.0f, 0.0f})) * m_speed * deltaTime;}
            if (input->IsKeyDown(GLFW_KEY_D)) {m_position += mpp::normalize(mpp::cross(m_camFront, {0.0f, 1.0f, 0.0f})) * m_speed * deltaTime;}
            if (input->IsKeyDown(GLFW_KEY_SPACE)) {m_position -= mpp::normalize(mpp::cross(m_camFront, {0.0f, 0.0f, 1.0f})) * m_speed * deltaTime;}
        }




        input->SetCursorMode(looking ? 2 : 0);
        m_viewMatrix = mpp::look_at(m_position, m_camFront + m_position, {0.0f, 1.0f, 0.0f});
    }

    mpp::vec3f FreeCamera::GetPosition() const {
        return m_position;
    }

    mpp::mat4f FreeCamera::GetViewMatrix() const {
        return m_viewMatrix;
    }


    //  OrbitCamera

    void OrbitCamera::Update(Input* input, float /*deltaTime*/, const mpp::vec3f&, bool suppressLook) {
        mpp::vec2f delta = input->GetMouseDelta();

        bool middleDown = input->IsMouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE);
        bool shiftHeld = input->IsShiftHeld();
        bool orbiting = !suppressLook && middleDown && !shiftHeld;
        bool panning = !suppressLook && middleDown && shiftHeld;

        if (orbiting) {
            m_yaw += delta.x * m_sens;
            m_pitch -= delta.y * m_sens;
            if (m_pitch > 90.0f) {
                m_pitch = 180.0f - m_pitch;
                m_yaw += 180.0f;
            } else if (m_pitch < -90.0f) {
                m_pitch = -180.0f - m_pitch;
                m_yaw += 180.0f;
            }
        }

        mpp::vec2f scroll;
        input->GetScroll(scroll);
        if (!suppressLook) {
            m_distance -= scroll.y * m_zoomSens;
            m_distance = mpp::clamp(m_distance, m_minDistance, m_maxDistance);
        }

        float yawRad = mpp::to_radians(m_yaw);
        float pitchRad = mpp::to_radians(m_pitch);

        // front = direction from eye toward target — matches the m_eye formula below, just negated
        mpp::vec3f front;
        front.x = -cos(pitchRad) * sin(yawRad);
        front.y = -sin(pitchRad);
        front.z = -cos(pitchRad) * cos(yawRad);
        front = mpp::normalize(front);

        if (panning) {
            mpp::vec3f worldUp = {0.0f, 1.0f, 0.0f};
            if (std::abs(mpp::dot(front, worldUp)) > 0.999f) {
                worldUp = {0.0f, 0.0f, 1.0f};
            }
            mpp::vec3f right = mpp::normalize(mpp::cross(front, worldUp));
            mpp::vec3f up = mpp::normalize(mpp::cross(right, front));
            m_target -= right * delta.x * m_panSens * m_distance;
            m_target += up * delta.y * m_panSens * m_distance;
        }

        m_eye.x = m_target.x + m_distance * cos(pitchRad) * sin(yawRad);
        m_eye.y = m_target.y + m_distance * sin(pitchRad);
        m_eye.z = m_target.z + m_distance * cos(pitchRad) * cos(yawRad);

        m_viewMatrix = mpp::look_at(m_eye, m_target, {0.0f, 1.0f, 0.0f});
    }

    mpp::vec3f OrbitCamera::GetPosition() const {
        return m_eye;
    }

    mpp::mat4f OrbitCamera::GetViewMatrix() const {
        return m_viewMatrix;
    }

    //  Camera

    Camera::Camera() : p_active(&m_orbitCam), em_mode(CameraType::Orbit) {}

    void Camera::Update(Input* input, float deltaTime, const mpp::vec3f& target = {0.0f,0.0f,0.0f}, bool suppressLook = false) {
        p_active->Update(input, deltaTime, target, suppressLook);
    }

    mpp::vec3f Camera::GetPosition() const {
        return p_active->GetPosition();
    }

    mpp::mat4f Camera::GetViewMatrix() const {
        return p_active->GetViewMatrix();
    }

    void Camera::Switch() {
        if (em_mode == CameraType::Free) {
            em_mode = CameraType::Orbit;
            p_active = &m_orbitCam;
        } else {
            em_mode = CameraType::Free;
            p_active = &m_freeCam;
        }
    }
    Camera::~Camera() = default;


    bool FreeCamera::IsDragging(Input* input) const { return false; }

    bool OrbitCamera::IsDragging(Input* input) const {
        return input->IsMouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE);
    }

    bool Camera::IsDragging(Input* input) const {
        return p_active->IsDragging(input);
    }
}