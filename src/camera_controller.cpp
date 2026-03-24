#include "camera_controller.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace
{
constexpr float kRotateSensitivity = 0.0085f;
constexpr float kPanSensitivity = 0.0038f;
constexpr float kZoomSensitivity = 0.12f;
constexpr float kMinPitch = -1.25f;
constexpr float kMaxPitch = 1.30f;
constexpr float kMinDistance = 6.0f;
constexpr float kMaxDistance = 80.0f;
}

void OrbitCameraController::Reset(Vector3 target, float distance)
{
    target_ = target;
    yaw_ = 2.35f;
    pitch_ = 0.55f;
    distance_ = std::clamp(distance, kMinDistance, kMaxDistance);
}

void OrbitCameraController::Update()
{
    const Vector2 mouseDelta = GetMouseDelta();

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        yaw_ -= mouseDelta.x * kRotateSensitivity;
        pitch_ += mouseDelta.y * kRotateSensitivity;
        pitch_ = std::clamp(pitch_, kMinPitch, kMaxPitch);
    }

    const float mouseWheel = GetMouseWheelMove();
    if (mouseWheel != 0.0f)
    {
        distance_ *= (1.0f - mouseWheel * kZoomSensitivity);
        distance_ = std::clamp(distance_, kMinDistance, kMaxDistance);
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
    {
        const Vector3 cameraPosition = GetPosition();
        const Vector3 forward = Vector3Normalize(Vector3Subtract(target_, cameraPosition));
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, Vector3{ 0.0f, 1.0f, 0.0f }));
        const Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));
        const float panScale = distance_ * kPanSensitivity;

        target_ = Vector3Subtract(target_, Vector3Scale(right, mouseDelta.x * panScale));
        target_ = Vector3Add(target_, Vector3Scale(up, mouseDelta.y * panScale));
    }
}

Camera3D OrbitCameraController::GetCamera() const
{
    Camera3D camera{};
    camera.position = GetPosition();
    camera.target = target_;
    camera.up = Vector3{ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

Vector3 OrbitCameraController::GetPosition() const
{
    const float cosPitch = cosf(pitch_);

    return Vector3{
        target_.x + distance_ * cosPitch * sinf(yaw_),
        target_.y + distance_ * sinf(pitch_),
        target_.z + distance_ * cosPitch * cosf(yaw_),
    };
}
