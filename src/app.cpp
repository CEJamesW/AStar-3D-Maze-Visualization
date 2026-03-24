#include "app.h"

#include <algorithm>
#include <array>
#include <random>
#include <sstream>
#include <string>

namespace
{
Color ScaleAlpha(Color color, float factor)
{
    factor = std::clamp(factor, 0.0f, 1.0f);
    color.a = static_cast<unsigned char>(std::clamp(factor * 255.0f, 0.0f, 255.0f));
    return color;
}

void DrawTextShadowed(const char* text, int x, int y, int size, Color color, Color shadow, int offset = 2)
{
    DrawText(text, x + offset, y + offset, size, shadow);
    DrawText(text, x, y, size, color);
}
}

App::App()
    : maze_(9, 5, 9, 1.35f, 1.0f)
{
    std::random_device randomDevice;
    nextSeed_ = randomDevice();
}

void App::Initialize()
{
    GenerateMaze(false);
}

void App::HandleInput()
{
    cameraController_.Update();

    if (IsKeyPressed(KEY_SPACE))
    {
        if (search_.IsFinished())
        {
            ResetSearch(false);
        }
        else
        {
            simulationPaused_ = !simulationPaused_;
        }
    }

    if (IsKeyPressed(KEY_R))
    {
        ResetSearch(false);
    }

    if (IsKeyPressed(KEY_G))
    {
        GenerateMaze(false);
    }

    if (IsKeyPressed(KEY_T))
    {
        isolateLayer_ = !isolateLayer_;
    }

    if (IsKeyPressed(KEY_C))
    {
        cameraController_.Reset(maze_.GetCenterWorldPosition(), GetCameraDistance());
    }

    if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_DOWN))
    {
        focusLayer_ = std::max(0, focusLayer_ - 1);
    }

    if (IsKeyPressed(KEY_RIGHT_BRACKET) || IsKeyPressed(KEY_UP))
    {
        focusLayer_ = std::min(maze_.GetHeight() - 1, focusLayer_ + 1);
    }

    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD))
    {
        stepsPerSecond_ = std::min(120.0f, stepsPerSecond_ + 6.0f);
    }

    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT))
    {
        stepsPerSecond_ = std::max(6.0f, stepsPerSecond_ - 6.0f);
    }
}

void App::Update(float deltaTime)
{
    if (!simulationPaused_ && search_.GetPhase() == SearchPhase::Running)
    {
        stepAccumulator_ += deltaTime * stepsPerSecond_;
        const int iterations = std::min(static_cast<int>(stepAccumulator_), 24);

        if (iterations > 0)
        {
            search_.Update(maze_, iterations);
            stepAccumulator_ -= static_cast<float>(iterations);
        }
    }

    if (search_.IsFinished())
    {
        simulationPaused_ = true;
    }
}

void App::Draw() const
{
    BeginDrawing();

    ClearBackground(Color{ 236, 240, 245, 255 });
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 250, 251, 252, 255 }, Color{ 226, 232, 240, 255 });

    DrawScene3D();
    DrawHud();

    EndDrawing();
}

void App::ResetSearch(bool autoRun)
{
    search_.Begin(maze_);
    simulationPaused_ = !autoRun;
    stepAccumulator_ = 0.0f;
}

void App::GenerateMaze(bool autoRun)
{
    maze_.Generate(nextSeed_++);
    search_.Begin(maze_);
    simulationPaused_ = !autoRun;
    isolateLayer_ = false;
    focusLayer_ = maze_.GetHeight() / 2;
    stepAccumulator_ = 0.0f;
    cameraController_.Reset(maze_.GetCenterWorldPosition(), GetCameraDistance());
}

float App::GetCameraDistance() const
{
    const float maxHorizontal = static_cast<float>(std::max(maze_.GetWidth(), maze_.GetDepth())) * maze_.GetSpacing();
    const float vertical = static_cast<float>(maze_.GetHeight()) * maze_.GetSpacing();
    return std::max(maxHorizontal, vertical) * 1.9f;
}

const char* App::GetPhaseLabel() const
{
    switch (search_.GetPhase())
    {
    case SearchPhase::Idle:
        return "空闲";
    case SearchPhase::Running:
        return simulationPaused_ ? "已暂停" : "搜索中";
    case SearchPhase::Success:
        return "已找到路径";
    case SearchPhase::Failure:
        return "无可达路径";
    default:
        return "未知状态";
    }
}

void App::DrawScene3D() const
{
    const Camera3D camera = cameraController_.GetCamera();
    const float wallSize = maze_.GetWallSize();
    const float floorHeight = 0.08f;
    const float wallOpacityBase = isolateLayer_ ? 0.16f : 0.38f;
    const float floorOpacityBase = isolateLayer_ ? 0.10f : 0.18f;

    BeginMode3D(camera);

    for (int index = 0; index < maze_.GetCellCount(); ++index)
    {
        const GridPosition position = maze_.PositionFromIndex(index);
        const Vector3 worldPosition = maze_.GetWorldPosition(position);
        const float layerFactor = isolateLayer_ ? (position.y == focusLayer_ ? 1.0f : 0.18f) : 1.0f;

        Vector3 floorPosition = worldPosition;
        floorPosition.y -= wallSize * 0.5f - floorHeight * 0.5f;

        DrawCubeV(
            floorPosition,
            Vector3{ wallSize * 0.84f, floorHeight, wallSize * 0.84f },
            ScaleAlpha(Color{ 120, 143, 156, 255 }, floorOpacityBase * layerFactor));

        const NodeState nodeState = search_.GetNodeState(index);
        const bool isStart = position == maze_.GetStart();
        const bool isGoal = position == maze_.GetGoal();

        if (maze_.IsWall(position))
        {
            DrawCubeV(
                worldPosition,
                Vector3{ wallSize, wallSize, wallSize },
                ScaleAlpha(Color{ 52, 73, 94, 255 }, wallOpacityBase * layerFactor));
        }
        else if (!isStart && !isGoal)
        {
            if (nodeState == NodeState::Open)
            {
                DrawCubeV(
                    worldPosition,
                    Vector3{ 0.34f, 0.34f, 0.34f },
                    ScaleAlpha(Color{ 59, 130, 246, 255 }, 0.88f * std::max(layerFactor, 0.45f)));
            }
            else if (nodeState == NodeState::Closed)
            {
                DrawCubeV(
                    worldPosition,
                    Vector3{ 0.28f, 0.28f, 0.28f },
                    ScaleAlpha(Color{ 249, 115, 22, 255 }, 0.80f * std::max(layerFactor, 0.40f)));
            }
            else if (nodeState == NodeState::Path)
            {
                DrawSphere(worldPosition, 0.16f, ScaleAlpha(Color{ 250, 204, 21, 255 }, std::max(layerFactor, 0.45f)));
            }
        }
    }

    const Vector3 startPosition = maze_.GetWorldPosition(maze_.GetStart());
    const Vector3 goalPosition = maze_.GetWorldPosition(maze_.GetGoal());

    SetDepthTestEnabled(0);

    const std::vector<GridPosition>& path = search_.GetPath();
    if (!path.empty())
    {
        for (std::size_t index = 1; index < path.size(); ++index)
        {
            const Vector3 from = maze_.GetWorldPosition(path[index - 1]);
            const Vector3 to = maze_.GetWorldPosition(path[index]);

            DrawCylinderEx(from, to, 0.22f, 0.22f, 16, Color{ 15, 23, 42, 165 });
            DrawCylinderEx(from, to, 0.12f, 0.12f, 16, Color{ 255, 214, 10, 255 });
        }

        for (const GridPosition& position : path)
        {
            const Vector3 nodePosition = maze_.GetWorldPosition(position);
            DrawSphere(nodePosition, 0.20f, Color{ 15, 23, 42, 155 });
            DrawSphere(nodePosition, 0.12f, Color{ 255, 242, 89, 255 });
        }
    }

    DrawSphere(startPosition, 0.34f, Color{ 3, 105, 79, 150 });
    DrawSphere(startPosition, 0.24f, Color{ 16, 185, 129, 255 });
    DrawSphere(goalPosition, 0.34f, Color{ 127, 29, 29, 150 });
    DrawSphere(goalPosition, 0.24f, Color{ 239, 68, 68, 255 });
    DrawSphereWires(startPosition, 0.38f, 14, 14, Color{ 6, 95, 70, 255 });
    DrawSphereWires(goalPosition, 0.38f, 14, 14, Color{ 127, 29, 29, 255 });

    SetDepthTestEnabled(1);

    EndMode3D();
}

void App::DrawHud() const
{
    const Color shadow{ 3, 7, 18, 220 };
    const Color panel{ 2, 6, 23, 236 };
    const Color panelBorder{ 148, 163, 184, 70 };
    const Color primary{ 244, 247, 250, 255 };
    const Color secondary{ 210, 221, 232, 255 };
    const Color accent{ 132, 215, 255, 255 };
    const Color muted{ 158, 176, 194, 255 };

    DrawRectangleRounded(Rectangle{ 16.0f, 16.0f, 348.0f, 292.0f }, 0.16f, 8, panel);
    DrawRectangleRounded(Rectangle{ 18.0f, 18.0f, 344.0f, 288.0f }, 0.16f, 8, panelBorder);
    DrawRectangleRounded(Rectangle{ 20.0f, 20.0f, 340.0f, 284.0f }, 0.16f, 8, panel);
    DrawTextShadowed("A* 三维迷宫", 30, 26, 18, primary, shadow);
    DrawTextShadowed(GetPhaseLabel(), 30, 52, 15, accent, shadow);

    std::ostringstream line1;
    line1 << "种子: " << maze_.GetSeed()
          << "   楼层: " << focusLayer_ + 1 << "/" << maze_.GetHeight();
    const std::string line1Text = line1.str();
    DrawTextShadowed(line1Text.c_str(), 30, 78, 14, secondary, shadow);

    std::ostringstream line2;
    line2 << "开放 " << search_.GetOpenCount()
          << "   关闭 " << search_.GetClosedCount()
          << "   路径 " << search_.GetPathCount();
    const std::string line2Text = line2.str();
    DrawTextShadowed(line2Text.c_str(), 30, 98, 14, secondary, shadow);

    std::ostringstream line3;
    line3 << "速度: " << static_cast<int>(stepsPerSecond_) << " 步/秒";
    const std::string line3Text = line3.str();
    DrawTextShadowed(line3Text.c_str(), 30, 118, 14, secondary, shadow);

    const std::array<const char*, 7> helpLines = {
        "左键拖动        旋转视角",
        "右键拖动        平移视角",
        "鼠标滚轮        缩放",
        "空格 / R         暂停、重置",
        "G / T            新迷宫、楼层聚焦",
        "[ ] / 上下键     切换楼层",
        "C / +/-          重置相机、速度",
    };

    int y = 146;
    for (const char* helpLine : helpLines)
    {
        DrawTextShadowed(helpLine, 30, y, 14, muted, shadow);
        y += 18;
    }

    DrawTextShadowed("绿色起点  红色终点  金色路径", 30, y + 6, 14, Color{ 255, 223, 92, 255 }, shadow);
}
