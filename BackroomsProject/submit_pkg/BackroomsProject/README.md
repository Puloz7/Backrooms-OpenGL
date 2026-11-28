# Backrooms — 第一视角低恐后室场景

基于 **C++ / OpenGL 3.3 Core / GLAD / GLFW / GLM** 的程序化第一人称场景。
所有几何、纹理、光照均在运行时由代码生成，**不包含任何外部图片、模型、贴图或音频文件**。

> 说明：本仓库只包含**本人编写的源码、着色器、文档与截图**。
> 第三方库（GLAD / GLFW 3.4 / GLM 0.9.8.5）由课程提供的环境包给出，按下方步骤放入即可编译。

---

## 1. 目录结构

```
BackroomsProject/
├── main.cpp                 主程序：渲染循环、输入、碰撞、小地图、HUD
├── Maze.h                   迷宫生成 / 地形高度 / 几何构建 / 碰撞检测
├── Camera.h                 第一人称相机类
├── Shader.h                 着色器加载类
├── shaders/                 独立 GLSL 文件（运行时从磁盘读取编译）
│   ├── scene.vert / scene.frag   主场景：程序化纹理 + 多点光照 + 雾
│   ├── dust.vert  / dust.frag    空气尘埃粒子
│   └── map.vert   / map.frag     右上角俯视小地图
├── screenshots/             6 张场景截图（体现不同区域与光照）
├── 项目说明文档.md           设计说明、低恐元素设计意图、截图、约束自查
├── CMakeLists.txt
└── README.md
```

---

## 2. 配置第三方库（使用课程提供的环境包）

在项目根目录下新建 `third_party` 文件夹，把环境包里的三个压缩包按下表解压放入：

| 环境包文件 | 解压后放到 | 结果路径 |
|---|---|---|
| `glad.zip` | `third_party/glad/` | `third_party/glad/include/` 和 `third_party/glad/src/glad.c` |
| `glfw-3.4.zip` | `third_party/glfw/` | `third_party/glfw/CMakeLists.txt` 等 |
| `glm-0.9.8.5.zip` | `third_party/glm/` | `third_party/glm/glm/` 等 |

完成后结构应为：

```
BackroomsProject/
├── third_party/
│   ├── glad/include/...  glad/src/glad.c
│   ├── glfw/CMakeLists.txt ...
│   └── glm/CMakeLists.txt ...
└── (其余源码文件)
```

---

## 3. 编译（Windows + Visual Studio 2022）

1. 安装环境包里的 `cmake-4.1.2-windows-x86_64.msi`。
2. 打开 **CMake (cmake-gui)**：
   - `Where is the source code`：选本项目根目录（含 `CMakeLists.txt` 那层）
   - `Where to build the binaries`：填 `项目根目录\build`
3. 点 **Configure** → 选 **Visual Studio 17 2022** / **x64** → Finish。
4. 出现 `Configuring done` 后点 **Generate**，再点 **Open Project**。
5. VS 中按 `Ctrl+Shift+B` 生成，右键 `Backrooms` 设为启动项目，按 `F5` 运行。

命令行方式：

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\Backrooms.exe
```

---

## 4. 操作说明

| 操作 | 按键 |
|---|---|
| 前进 / 后退 / 左移 / 右移 | `W` / `S` / `A` / `D` |
| 环顾四周 | 移动鼠标（点窗口后鼠标锁定） |
| 加速奔跑 | 按住 `Left Shift` |
| 退出 | `Esc` |

标题栏每秒刷新显示 FPS、相机坐标与种子；右上角为俯视小地图（墙=黄线，灯=亮黄块，玩家=红三角）。

---

## 5. 可选命令行参数

```bash
Backrooms.exe --seed 20251128
Backrooms.exe --seed 20251128 --pos 2 2 0 0
Backrooms.exe --seed 20251128 --pos 2 2 0 0 --shot shot.ppm
```

`--seed` 复现布局，`--pos X Z YAW PITCH` 设定出生点，`--shot FILE.ppm` 自动截图。

---

## 6. 约束合规说明

- ✅ C++ 版 OpenGL，未使用游戏引擎 / 渲染框架 / 模型加载库
- ✅ 着色器为独立 `.vert`/`.frag`，运行时从磁盘读取编译
- ✅ 几何与纹理全部代码生成，无外部素材文件
- ✅ 随机布局、上下坡、≥6 走廊、多转角、含分支、连通可走通
- ✅ 第一人称 WASD、鼠标视角、圆-AABB 碰撞、视点贴合地形
- ✅ 指数平方雾；≥2 个点光源、距离衰减；标题栏 FPS/坐标；右上角小地图
- ✅ 低恐氛围向，无强闪、血腥、肢体、强恐内容
