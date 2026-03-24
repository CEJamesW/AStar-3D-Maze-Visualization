# A* 三维迷宫可视化

这是一个基于 C++ 实现的三维迷宫 A* 路径搜索可视化程序。

项目支持：

- 真实三维网格迷宫，不是二维伪 3D
- 鼠标拖动 3D 视角
- A* 搜索过程可视化
- 最终路径高亮显示，且不会被墙体遮挡
- 中文界面
- Windows 下 `Release|x64` 静态运行库构建，便于直接分发

## 运行效果

程序启动后会默认最大化窗口，并显示：

- 三维迷宫体素
- 起点、终点
- 搜索中的开放集、关闭集
- 最终金色高亮路径
- 左上角状态信息与操作说明

## 运行方式

如果你只想直接运行，使用下面这个文件：

- `x64/Release/A星三维迷宫问题.exe`

当前 `Release` 版本已经是静态 CRT 构建，不依赖 VC 动态运行库。
经检查，最终只依赖系统自带 DLL：

- `KERNEL32.dll`
- `USER32.dll`
- `GDI32.dll`
- `OPENGL32.dll`
- `GLU32.dll`

因此一般情况下，把 `exe` 复制到别的 Windows 机器上即可直接运行。

## 操作说明

- 鼠标左键拖动：旋转视角
- 鼠标右键拖动：平移视角
- 鼠标滚轮：缩放
- `空格`：开始 / 暂停搜索
- `R`：重置当前搜索
- `G`：生成新的迷宫
- `T`：切换楼层聚焦模式
- `[` `]`：切换楼层
- `上 / 下`：切换楼层
- `C`：重置相机
- `+ / -`：调整搜索速度

## 构建方法

### 方式 1：Visual Studio

1. 用 Visual Studio 打开 `A星三维迷宫问题.slnx`
2. 选择 `Release | x64`
3. 生成项目

输出文件位于：

- `x64/Release/A星三维迷宫问题.exe`

### 方式 2：MSBuild

在项目根目录执行：

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "A星三维迷宫问题.vcxproj" `
  /t:Rebuild `
  /p:Configuration=Release `
  /p:Platform=x64 `
  /m
```

## 技术说明

项目主体逻辑使用 C++20 编写，包含以下模块：

- `src/main.cpp`
  程序入口与窗口初始化
- `src/app.cpp`
  应用状态、输入处理、HUD、场景调度
- `src/maze3d.cpp`
  三维迷宫数据结构与迷宫生成
- `src/astar3d.cpp`
  三维 A* 搜索
- `src/camera_controller.cpp`
  鼠标轨道相机控制

图形层没有依赖外部 `raylib` 二进制，而是使用项目内置的最小兼容层：

- `src/raylib.h`
- `src/raymath.h`
- `src/raylib_compat.cpp`

底层实现为：

- Win32
- OpenGL / GLU
- GDI 抗锯齿文字叠加

这样做的目的是：

- 避免额外 DLL 分发
- 保证当前工作区可直接构建
- 让最终 `Release` 产物更容易交付给其他人使用

## 目录结构

```text
.
|-- README.md
|-- A星三维迷宫问题.slnx
|-- A星三维迷宫问题.vcxproj
|-- src/
|   |-- main.cpp
|   |-- app.h
|   |-- app.cpp
|   |-- maze3d.h
|   |-- maze3d.cpp
|   |-- astar3d.h
|   |-- astar3d.cpp
|   |-- camera_controller.h
|   |-- camera_controller.cpp
|   |-- raylib.h
|   |-- raymath.h
|   `-- raylib_compat.cpp
`-- x64/
    `-- Release/
        `-- A星三维迷宫问题.exe
```

## 环境要求

- Windows 10 / 11
- Visual Studio 2022
- C++ 桌面开发工具链
- MSVC v145 工具集

## 已实现内容

- 三维迷宫生成
- 三维 A* 搜索
- 搜索动画
- 最终路径顶层高亮
- 鼠标交互视角
- 中文 HUD
- 默认最大化窗口
- 垂直同步优先
- `Release|x64` 静态 CRT 构建

## 备注

- 项目根目录保留了早期 `vcpkg.json` 和计划文档，但当前可运行版本不依赖外部 `raylib` 包恢复
- 若后续要继续提升抗锯齿质量，可以进一步引入真正的多重采样像素格式或现代 OpenGL 渲染路径
