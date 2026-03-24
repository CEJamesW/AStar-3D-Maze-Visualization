#pragma once

#include <cstdint>

#include "astar3d.h"
#include "camera_controller.h"
#include "maze3d.h"

class App
{
public:
    App();

    void Initialize();
    void HandleInput();
    void Update(float deltaTime);
    void Draw() const;

private:
    void ResetSearch(bool autoRun);
    void GenerateMaze(bool autoRun);
    float GetCameraDistance() const;
    const char* GetPhaseLabel() const;

    void DrawScene3D() const;
    void DrawHud() const;

    Maze3D maze_;
    AStar3D search_;
    OrbitCameraController cameraController_;
    std::uint32_t nextSeed_ = 1;
    bool simulationPaused_ = true;
    bool isolateLayer_ = false;
    int focusLayer_ = 0;
    float stepAccumulator_ = 0.0f;
    float stepsPerSecond_ = 36.0f;
};
