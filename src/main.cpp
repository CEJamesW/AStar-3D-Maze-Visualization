#include "app.h"

#include "raylib.h"

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1440, 900, "A* 三维迷宫");
    SetTargetFPS(120);

    App app;
    app.Initialize();

    while (!WindowShouldClose())
    {
        app.HandleInput();
        app.Update(GetFrameTime());
        app.Draw();
    }

    CloseWindow();
    return 0;
}
