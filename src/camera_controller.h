#pragma once

#include "raylib.h"

class OrbitCameraController
{
public:
    void Reset(Vector3 target, float distance);
    void Update();
    Camera3D GetCamera() const;

private:
    Vector3 target_{};
    float yaw_ = 2.35f;
    float pitch_ = 0.55f;
    float distance_ = 24.0f;

    Vector3 GetPosition() const;
};
