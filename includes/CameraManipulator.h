#pragma once

#include <glm/glm.hpp>

class Camera;

struct SDL_KeyboardEvent;
struct SDL_MouseMotionEvent;
struct SDL_MouseWheelEvent;

class CameraManipulator
{
public:
    CameraManipulator(Camera &camera);

    ~CameraManipulator();

    void SetStateFromCamera();
    void Update( float _deltaTime );

    inline void  SetSpeed(float _speed) { m_speed = _speed; }
    inline float GetSpeed() const noexcept { return m_speed; }

    void KeyboardDown(const SDL_KeyboardEvent& key);
    void KeyboardUp(const SDL_KeyboardEvent& key);
    void MouseMove(const SDL_MouseMotionEvent& mouse);
    void MouseWheel(const SDL_MouseWheelEvent& wheel );

private:
    Camera &m_rCamera;

    // The u coordinate is part of the spherical coordinate pair (u, v),
    // which defines the look direction from the m_eye position.
    float    m_u = 0.0f;

    // The v coordinate is part of the spherical coordinate pair (u, v),
    // which defines the look direction from the m_eye position.
    float    m_v = 0.0f;

    // Distance between the look-at target and the camera.
    float    m_distance = 0.0f;

    // Center of the orbit.
    glm::vec3 m_center = glm::vec3( 0.0f );

    // World's up vector for the camera.
    glm::vec3 m_worldUp = glm::vec3( 0.0f, 1.0f, 0.0f );

    // Camera movement speed.
    float m_speed = 16.0f;

    // Movement indicators for the different directions.
    float    m_goForward = 0.0f;
    float    m_goRight   = 0.0f;
    float   m_goUp      = 0.0f;
};