#pragma once

typedef struct Vector2
{
    float x;
    float y;
} Vector2;

typedef struct Vector3
{
    float x;
    float y;
    float z;
} Vector3;

typedef struct Color
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

typedef struct Rectangle
{
    float x;
    float y;
    float width;
    float height;
} Rectangle;

typedef struct Camera3D
{
    Vector3 position;
    Vector3 target;
    Vector3 up;
    float fovy;
    int projection;
} Camera3D;

enum ConfigFlags
{
    FLAG_MSAA_4X_HINT = 0x00000020,
    FLAG_WINDOW_RESIZABLE = 0x00000004,
};

enum CameraProjection
{
    CAMERA_PERSPECTIVE = 0,
};

enum MouseButton
{
    MOUSE_BUTTON_LEFT = 0,
    MOUSE_BUTTON_RIGHT = 1,
    MOUSE_BUTTON_MIDDLE = 2,
};

enum KeyboardKey
{
    KEY_SPACE = 32,
    KEY_R = 'R',
    KEY_G = 'G',
    KEY_T = 'T',
    KEY_C = 'C',
    KEY_UP = 38,
    KEY_DOWN = 40,
    KEY_EQUAL = 187,
    KEY_MINUS = 189,
    KEY_LEFT_BRACKET = 219,
    KEY_RIGHT_BRACKET = 221,
    KEY_KP_ADD = 107,
    KEY_KP_SUBTRACT = 109,
};

#ifdef __cplusplus
extern "C" {
#endif

void SetConfigFlags(unsigned int flags);
void InitWindow(int width, int height, const char* title);
void CloseWindow(void);
int WindowShouldClose(void);
void SetTargetFPS(int fps);
float GetFrameTime(void);
int GetScreenWidth(void);
int GetScreenHeight(void);

void BeginDrawing(void);
void EndDrawing(void);
void ClearBackground(Color color);

void BeginMode3D(Camera3D camera);
void EndMode3D(void);
void SetDepthTestEnabled(int enabled);

void DrawRectangleGradientV(int posX, int posY, int width, int height, Color top, Color bottom);
void DrawRectangleRounded(Rectangle rec, float roundness, int segments, Color color);
void DrawText(const char* text, int posX, int posY, int fontSize, Color color);

void DrawGrid(int slices, float spacing);
void DrawCubeV(Vector3 position, Vector3 size, Color color);
void DrawCubeWiresV(Vector3 position, Vector3 size, Color color);
void DrawSphere(Vector3 centerPos, float radius, Color color);
void DrawSphereWires(Vector3 centerPos, float radius, int rings, int slices, Color color);
void DrawCylinderEx(Vector3 startPos, Vector3 endPos, float startRadius, float endRadius, int sides, Color color);

int IsKeyPressed(int key);
int IsMouseButtonDown(int button);
Vector2 GetMouseDelta(void);
float GetMouseWheelMove(void);

#ifdef __cplusplus
}
#endif
