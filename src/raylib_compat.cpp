#define NOMINMAX
#include "raylib.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable : 4005)
#define CloseWindow Win32CloseWindow
#define Rectangle Win32Rectangle
#define DrawText Win32DrawText
#include <windows.h>
#include <windowsx.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#undef DrawText
#undef Rectangle
#undef CloseWindow
#pragma warning(pop)

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

namespace
{
struct FontCacheEntry
{
    int size = 0;
    HFONT font = nullptr;
};

struct TextCommand
{
    std::string text;
    int x = 0;
    int y = 0;
    int size = 12;
    Color color{};
};

struct RaylibContext
{
    HWND window = nullptr;
    HDC deviceContext = nullptr;
    HGLRC renderingContext = nullptr;
    int width = 0;
    int height = 0;
    unsigned int configFlags = 0;
    bool closeRequested = false;
    bool vsyncEnabled = false;
    float targetFrameTime = 0.0f;
    float frameTime = 1.0f / 60.0f;
    std::chrono::steady_clock::time_point lastFrameTick = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point frameStartTick = std::chrono::steady_clock::now();
    std::array<bool, 512> keyDown{};
    std::array<bool, 512> keyPressed{};
    std::array<bool, 8> mouseDown{};
    Vector2 mouseDelta{ 0.0f, 0.0f };
    float mouseWheel = 0.0f;
    POINT lastMousePosition{};
    bool hasMousePosition = false;
    std::vector<FontCacheEntry> fonts;
    std::vector<TextCommand> textCommands;
};

RaylibContext gContext;
const wchar_t kWindowClassName[] = L"AStar3DMazeWindowClass";
using WglSwapIntervalExtProc = BOOL(WINAPI*)(int);
WglSwapIntervalExtProc gSwapIntervalExt = nullptr;

void ApplyColor(Color color)
{
    glColor4ub(color.r, color.g, color.b, color.a);
}

void Setup2DProjection()
{
    glViewport(0, 0, gContext.width, gContext.height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(gContext.width), static_cast<double>(gContext.height), 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
}

void DrawFilledRectangle(float x, float y, float width, float height, Color color)
{
    ApplyColor(color);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

void DrawLineVertex(Vector3 position)
{
    glVertex3f(position.x, position.y, position.z);
}

FontCacheEntry* GetFontEntry(int size)
{
    for (FontCacheEntry& entry : gContext.fonts)
    {
        if (entry.size == size)
        {
            return &entry;
        }
    }

    FontCacheEntry entry{};
    entry.size = size;
    entry.font = CreateFontA(
        -size,
        0,
        0,
        0,
        FW_SEMIBOLD,
        FALSE,
        FALSE,
        FALSE,
        ANSI_CHARSET,
        OUT_TT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_NATURAL_QUALITY,
        FF_DONTCARE,
        "Segoe UI");

    gContext.fonts.push_back(entry);
    return &gContext.fonts.back();
}

std::wstring Utf8ToWide(const std::string& text)
{
    if (text.empty())
    {
        return std::wstring();
    }

    const int wideLength = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (wideLength <= 0)
    {
        return std::wstring();
    }

    std::wstring wideText(static_cast<std::size_t>(wideLength), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wideText.data(), wideLength);
    if (!wideText.empty() && wideText.back() == L'\0')
    {
        wideText.pop_back();
    }

    return wideText;
}

void DrawTextCommandOpenGL(const TextCommand& command)
{
    FontCacheEntry* fontEntry = GetFontEntry(std::max(command.size, 8));
    const std::wstring wideText = Utf8ToWide(command.text);
    if (wideText.empty())
    {
        return;
    }

    constexpr int padding = 4;

    HDC memoryDc = CreateCompatibleDC(gContext.deviceContext);
    HFONT previousFont = static_cast<HFONT>(SelectObject(memoryDc, fontEntry->font));

    SIZE textSize{};
    GetTextExtentPoint32W(memoryDc, wideText.c_str(), static_cast<int>(wideText.size()), &textSize);

    const int bitmapWidth = std::max(1, static_cast<int>(textSize.cx) + padding * 2);
    const int bitmapHeight = std::max(1, static_cast<int>(textSize.cy) + padding * 2);

    BITMAPINFO bitmapInfo{};
    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = bitmapWidth;
    bitmapInfo.bmiHeader.biHeight = -bitmapHeight;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;

    void* dibBits = nullptr;
    HBITMAP bitmap = CreateDIBSection(memoryDc, &bitmapInfo, DIB_RGB_COLORS, &dibBits, nullptr, 0);
    HBITMAP previousBitmap = static_cast<HBITMAP>(SelectObject(memoryDc, bitmap));

    std::memset(dibBits, 0, static_cast<std::size_t>(bitmapWidth) * static_cast<std::size_t>(bitmapHeight) * 4);
    SetBkMode(memoryDc, TRANSPARENT);
    SetTextColor(memoryDc, RGB(255, 255, 255));
    TextOutW(memoryDc, padding, padding, wideText.c_str(), static_cast<int>(wideText.size()));

    std::vector<unsigned char> rgba(static_cast<std::size_t>(bitmapWidth) * static_cast<std::size_t>(bitmapHeight) * 4, 0);
    const unsigned char* src = static_cast<const unsigned char*>(dibBits);
    for (int y = 0; y < bitmapHeight; ++y)
    {
        for (int x = 0; x < bitmapWidth; ++x)
        {
            const std::size_t pixelIndex = static_cast<std::size_t>(y) * static_cast<std::size_t>(bitmapWidth) + static_cast<std::size_t>(x);
            const unsigned char b = src[pixelIndex * 4 + 0];
            const unsigned char g = src[pixelIndex * 4 + 1];
            const unsigned char r = src[pixelIndex * 4 + 2];
            const unsigned char alpha = std::max({ r, g, b });

            rgba[pixelIndex * 4 + 0] = command.color.r;
            rgba[pixelIndex * 4 + 1] = command.color.g;
            rgba[pixelIndex * 4 + 2] = command.color.b;
            rgba[pixelIndex * 4 + 3] = alpha;
        }
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, bitmapWidth, bitmapHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glColor4ub(255, 255, 255, 255);

    const float left = static_cast<float>(command.x);
    const float top = static_cast<float>(command.y);
    const float right = left + static_cast<float>(bitmapWidth);
    const float bottom = top + static_cast<float>(bitmapHeight);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(left, top);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(right, top);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(right, bottom);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(left, bottom);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &textureId);

    SelectObject(memoryDc, previousBitmap);
    DeleteObject(bitmap);
    SelectObject(memoryDc, previousFont);
    DeleteDC(memoryDc);
}

void DrawQuadFace(Vector3 a, Vector3 b, Vector3 c, Vector3 d)
{
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
    glVertex3f(c.x, c.y, c.z);
    glVertex3f(d.x, d.y, d.z);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CLOSE:
        gContext.closeRequested = true;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        gContext.width = LOWORD(lParam);
        gContext.height = HIWORD(lParam);
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wParam < gContext.keyDown.size())
        {
            if (!gContext.keyDown[static_cast<std::size_t>(wParam)])
            {
                gContext.keyPressed[static_cast<std::size_t>(wParam)] = true;
            }
            gContext.keyDown[static_cast<std::size_t>(wParam)] = true;
        }
        return 0;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (wParam < gContext.keyDown.size())
        {
            gContext.keyDown[static_cast<std::size_t>(wParam)] = false;
        }
        return 0;
    case WM_LBUTTONDOWN:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_LEFT)] = true;
        SetCapture(hwnd);
        return 0;
    case WM_LBUTTONUP:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_LEFT)] = false;
        ReleaseCapture();
        return 0;
    case WM_RBUTTONDOWN:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_RIGHT)] = true;
        SetCapture(hwnd);
        return 0;
    case WM_RBUTTONUP:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_RIGHT)] = false;
        ReleaseCapture();
        return 0;
    case WM_MBUTTONDOWN:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_MIDDLE)] = true;
        SetCapture(hwnd);
        return 0;
    case WM_MBUTTONUP:
        gContext.mouseDown[static_cast<std::size_t>(MOUSE_BUTTON_MIDDLE)] = false;
        ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
    {
        const POINT currentPoint{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (gContext.hasMousePosition)
        {
            gContext.mouseDelta.x += static_cast<float>(currentPoint.x - gContext.lastMousePosition.x);
            gContext.mouseDelta.y += static_cast<float>(currentPoint.y - gContext.lastMousePosition.y);
        }
        gContext.lastMousePosition = currentPoint;
        gContext.hasMousePosition = true;
        return 0;
    }
    case WM_MOUSEWHEEL:
        gContext.mouseWheel += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}
}

void SetConfigFlags(unsigned int flags)
{
    gContext.configFlags = flags;
}

void InitWindow(int width, int height, const char* title)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);

    WNDCLASSW windowClass{};
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kWindowClassName;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&windowClass);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    if ((gContext.configFlags & FLAG_WINDOW_RESIZABLE) != 0)
    {
        style |= WS_MAXIMIZEBOX | WS_THICKFRAME;
    }

    RECT rect{ 0, 0, width, height };
    AdjustWindowRect(&rect, style, FALSE);

    const std::wstring wideTitle = Utf8ToWide(title != nullptr ? std::string(title) : std::string());

    gContext.window = CreateWindowW(
        kWindowClassName,
        wideTitle.empty() ? L"" : wideTitle.c_str(),
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        instance,
        nullptr);

    gContext.deviceContext = GetDC(gContext.window);

    PIXELFORMATDESCRIPTOR pixelFormat{};
    pixelFormat.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pixelFormat.nVersion = 1;
    pixelFormat.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pixelFormat.iPixelType = PFD_TYPE_RGBA;
    pixelFormat.cColorBits = 32;
    pixelFormat.cAlphaBits = 8;
    pixelFormat.cDepthBits = 24;
    pixelFormat.cStencilBits = 8;
    pixelFormat.iLayerType = PFD_MAIN_PLANE;

    const int format = ChoosePixelFormat(gContext.deviceContext, &pixelFormat);
    SetPixelFormat(gContext.deviceContext, format, &pixelFormat);

    gContext.renderingContext = wglCreateContext(gContext.deviceContext);
    wglMakeCurrent(gContext.deviceContext, gContext.renderingContext);

    ShowWindow(gContext.window, SW_SHOWMAXIMIZED);
    UpdateWindow(gContext.window);

    RECT clientRect{};
    GetClientRect(gContext.window, &clientRect);
    gContext.width = clientRect.right - clientRect.left;
    gContext.height = clientRect.bottom - clientRect.top;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glClearDepth(1.0);

    gSwapIntervalExt = reinterpret_cast<WglSwapIntervalExtProc>(wglGetProcAddress("wglSwapIntervalEXT"));
    if (gSwapIntervalExt != nullptr)
    {
        gContext.vsyncEnabled = gSwapIntervalExt(1) == TRUE;
    }

    gContext.lastFrameTick = std::chrono::steady_clock::now();
    gContext.frameStartTick = gContext.lastFrameTick;
}

void CloseWindow(void)
{
    for (FontCacheEntry& entry : gContext.fonts)
    {
        if (entry.font != nullptr)
        {
            DeleteObject(entry.font);
        }
    }

    if (gContext.renderingContext != nullptr)
    {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(gContext.renderingContext);
        gContext.renderingContext = nullptr;
    }

    if (gContext.window != nullptr && gContext.deviceContext != nullptr)
    {
        ReleaseDC(gContext.window, gContext.deviceContext);
        gContext.deviceContext = nullptr;
    }

    if (gContext.window != nullptr)
    {
        DestroyWindow(gContext.window);
        gContext.window = nullptr;
    }
}

int WindowShouldClose(void)
{
    MSG message{};
    while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE))
    {
        if (message.message == WM_QUIT)
        {
            gContext.closeRequested = true;
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    const auto now = std::chrono::steady_clock::now();
    gContext.frameTime = std::chrono::duration<float>(now - gContext.lastFrameTick).count();
    gContext.lastFrameTick = now;
    gContext.frameStartTick = now;

    return gContext.closeRequested ? 1 : 0;
}

void SetTargetFPS(int fps)
{
    gContext.targetFrameTime = fps > 0 ? (1.0f / static_cast<float>(fps)) : 0.0f;
}

float GetFrameTime(void)
{
    return gContext.frameTime;
}

int GetScreenWidth(void)
{
    return gContext.width;
}

int GetScreenHeight(void)
{
    return gContext.height;
}

void BeginDrawing(void)
{
    glViewport(0, 0, gContext.width, gContext.height);
}

void EndDrawing(void)
{
    Setup2DProjection();
    for (const TextCommand& command : gContext.textCommands)
    {
        DrawTextCommandOpenGL(command);
    }

    SwapBuffers(gContext.deviceContext);

    if (!gContext.vsyncEnabled && gContext.targetFrameTime > 0.0f)
    {
        const auto elapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - gContext.frameStartTick).count();
        if (elapsed < gContext.targetFrameTime)
        {
            const DWORD sleepMs = static_cast<DWORD>((gContext.targetFrameTime - elapsed) * 1000.0f);
            if (sleepMs > 0)
            {
                Sleep(sleepMs);
            }
        }
    }

    gContext.keyPressed.fill(false);
    gContext.mouseDelta = Vector2{ 0.0f, 0.0f };
    gContext.mouseWheel = 0.0f;
    gContext.textCommands.clear();
}

void ClearBackground(Color color)
{
    glClearColor(
        static_cast<float>(color.r) / 255.0f,
        static_cast<float>(color.g) / 255.0f,
        static_cast<float>(color.b) / 255.0f,
        static_cast<float>(color.a) / 255.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Setup2DProjection();
}

void BeginMode3D(Camera3D camera)
{
    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, gContext.width, gContext.height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double aspect = gContext.height != 0 ? static_cast<double>(gContext.width) / static_cast<double>(gContext.height) : 1.0;
    gluPerspective(camera.fovy, aspect, 0.1, 1000.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(
        camera.position.x, camera.position.y, camera.position.z,
        camera.target.x, camera.target.y, camera.target.z,
        camera.up.x, camera.up.y, camera.up.z);
}

void EndMode3D(void)
{
    Setup2DProjection();
}

void SetDepthTestEnabled(int enabled)
{
    if (enabled != 0)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }
}

void DrawRectangleGradientV(int posX, int posY, int width, int height, Color top, Color bottom)
{
    Setup2DProjection();
    glBegin(GL_QUADS);
    ApplyColor(top);
    glVertex2f(static_cast<float>(posX), static_cast<float>(posY));
    glVertex2f(static_cast<float>(posX + width), static_cast<float>(posY));
    ApplyColor(bottom);
    glVertex2f(static_cast<float>(posX + width), static_cast<float>(posY + height));
    glVertex2f(static_cast<float>(posX), static_cast<float>(posY + height));
    glEnd();
}

void DrawRectangleRounded(Rectangle rec, float, int, Color color)
{
    Setup2DProjection();
    DrawFilledRectangle(rec.x, rec.y, rec.width, rec.height, color);
}

void DrawText(const char* text, int posX, int posY, int fontSize, Color color)
{
    if (text == nullptr)
    {
        return;
    }

    gContext.textCommands.push_back(TextCommand{
        std::string(text),
        posX,
        posY,
        fontSize,
        color,
    });
}

void DrawGrid(int slices, float spacing)
{
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -slices; i <= slices; ++i)
    {
        const float position = static_cast<float>(i) * spacing;
        ApplyColor(Color{ 180, 190, 200, 120 });
        glVertex3f(position, 0.0f, static_cast<float>(-slices) * spacing);
        glVertex3f(position, 0.0f, static_cast<float>(slices) * spacing);
        glVertex3f(static_cast<float>(-slices) * spacing, 0.0f, position);
        glVertex3f(static_cast<float>(slices) * spacing, 0.0f, position);
    }
    glEnd();
}

void DrawCubeV(Vector3 position, Vector3 size, Color color)
{
    const float hx = size.x * 0.5f;
    const float hy = size.y * 0.5f;
    const float hz = size.z * 0.5f;

    const Vector3 p1{ position.x - hx, position.y - hy, position.z - hz };
    const Vector3 p2{ position.x + hx, position.y - hy, position.z - hz };
    const Vector3 p3{ position.x + hx, position.y + hy, position.z - hz };
    const Vector3 p4{ position.x - hx, position.y + hy, position.z - hz };
    const Vector3 p5{ position.x - hx, position.y - hy, position.z + hz };
    const Vector3 p6{ position.x + hx, position.y - hy, position.z + hz };
    const Vector3 p7{ position.x + hx, position.y + hy, position.z + hz };
    const Vector3 p8{ position.x - hx, position.y + hy, position.z + hz };

    ApplyColor(color);
    glBegin(GL_QUADS);
    DrawQuadFace(p1, p2, p3, p4);
    DrawQuadFace(p5, p6, p7, p8);
    DrawQuadFace(p1, p5, p8, p4);
    DrawQuadFace(p2, p6, p7, p3);
    DrawQuadFace(p4, p3, p7, p8);
    DrawQuadFace(p1, p2, p6, p5);
    glEnd();
}

void DrawCubeWiresV(Vector3 position, Vector3 size, Color color)
{
    const float hx = size.x * 0.5f;
    const float hy = size.y * 0.5f;
    const float hz = size.z * 0.5f;

    const Vector3 p1{ position.x - hx, position.y - hy, position.z - hz };
    const Vector3 p2{ position.x + hx, position.y - hy, position.z - hz };
    const Vector3 p3{ position.x + hx, position.y + hy, position.z - hz };
    const Vector3 p4{ position.x - hx, position.y + hy, position.z - hz };
    const Vector3 p5{ position.x - hx, position.y - hy, position.z + hz };
    const Vector3 p6{ position.x + hx, position.y - hy, position.z + hz };
    const Vector3 p7{ position.x + hx, position.y + hy, position.z + hz };
    const Vector3 p8{ position.x - hx, position.y + hy, position.z + hz };

    ApplyColor(color);
    glBegin(GL_LINES);
    DrawLineVertex(p1); DrawLineVertex(p2);
    DrawLineVertex(p2); DrawLineVertex(p3);
    DrawLineVertex(p3); DrawLineVertex(p4);
    DrawLineVertex(p4); DrawLineVertex(p1);
    DrawLineVertex(p5); DrawLineVertex(p6);
    DrawLineVertex(p6); DrawLineVertex(p7);
    DrawLineVertex(p7); DrawLineVertex(p8);
    DrawLineVertex(p8); DrawLineVertex(p5);
    DrawLineVertex(p1); DrawLineVertex(p5);
    DrawLineVertex(p2); DrawLineVertex(p6);
    DrawLineVertex(p3); DrawLineVertex(p7);
    DrawLineVertex(p4); DrawLineVertex(p8);
    glEnd();
}

void DrawSphere(Vector3 centerPos, float radius, Color color)
{
    GLUquadric* quadric = gluNewQuadric();
    glPushMatrix();
    glTranslatef(centerPos.x, centerPos.y, centerPos.z);
    ApplyColor(color);
    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluSphere(quadric, radius, 28, 20);
    glPopMatrix();
    gluDeleteQuadric(quadric);
}

void DrawSphereWires(Vector3 centerPos, float radius, int rings, int slices, Color color)
{
    GLUquadric* quadric = gluNewQuadric();
    glPushMatrix();
    glTranslatef(centerPos.x, centerPos.y, centerPos.z);
    ApplyColor(color);
    gluQuadricDrawStyle(quadric, GLU_LINE);
    gluSphere(quadric, radius, std::max(slices, 16), std::max(rings, 12));
    glPopMatrix();
    gluDeleteQuadric(quadric);
}

void DrawCylinderEx(Vector3 startPos, Vector3 endPos, float startRadius, float endRadius, int sides, Color color)
{
    const Vector3 direction{
        endPos.x - startPos.x,
        endPos.y - startPos.y,
        endPos.z - startPos.z,
    };

    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length <= 0.0001f)
    {
        return;
    }

    const Vector3 normalized{
        direction.x / length,
        direction.y / length,
        direction.z / length,
    };

    const Vector3 baseAxis{ 0.0f, 0.0f, 1.0f };
    Vector3 rotationAxis{
        baseAxis.y * normalized.z - baseAxis.z * normalized.y,
        baseAxis.z * normalized.x - baseAxis.x * normalized.z,
        baseAxis.x * normalized.y - baseAxis.y * normalized.x,
    };

    float axisLength = std::sqrt(rotationAxis.x * rotationAxis.x + rotationAxis.y * rotationAxis.y + rotationAxis.z * rotationAxis.z);
    const float dot = std::clamp(baseAxis.x * normalized.x + baseAxis.y * normalized.y + baseAxis.z * normalized.z, -1.0f, 1.0f);
    const float angle = std::acos(dot) * 57.2957795f;

    if (axisLength <= 0.0001f)
    {
        rotationAxis = Vector3{ 1.0f, 0.0f, 0.0f };
        axisLength = 1.0f;
    }

    rotationAxis.x /= axisLength;
    rotationAxis.y /= axisLength;
    rotationAxis.z /= axisLength;

    GLUquadric* quadric = gluNewQuadric();
    glPushMatrix();
    glTranslatef(startPos.x, startPos.y, startPos.z);
    glRotatef(angle, rotationAxis.x, rotationAxis.y, rotationAxis.z);
    ApplyColor(color);
    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluCylinder(quadric, startRadius, endRadius, length, std::max(sides, 6), 1);
    glPopMatrix();
    gluDeleteQuadric(quadric);
}

int IsKeyPressed(int key)
{
    if (key < 0 || key >= static_cast<int>(gContext.keyPressed.size()))
    {
        return 0;
    }

    return gContext.keyPressed[static_cast<std::size_t>(key)] ? 1 : 0;
}

int IsMouseButtonDown(int button)
{
    if (button < 0 || button >= static_cast<int>(gContext.mouseDown.size()))
    {
        return 0;
    }

    return gContext.mouseDown[static_cast<std::size_t>(button)] ? 1 : 0;
}

Vector2 GetMouseDelta(void)
{
    return gContext.mouseDelta;
}

float GetMouseWheelMove(void)
{
    return gContext.mouseWheel;
}
