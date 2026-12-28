# LumenRenderer

LumenRenderer 是一个用 C++17 编写的 CPU 路径追踪渲染器。用相机阵列渲染一次并保存光场后，就可以尝试不同的焦点深度，无需重新渲染场景。

GUI 里程碑、当前进度和后续研究方向见[项目路线图](docs/ROADMAP.md)。

## 构建命令行工具（CLI）

构建需要 CMake、C 编译器和支持多线程的 C++17 编译器。以下命令使用 Unix Shell，每组命令都从仓库根目录执行。CLI 和 GUI 使用独立的构建目录。

```sh
cmake -S . -B cmake-build-cli -DCMAKE_BUILD_TYPE=Release -DLUMEN_BUILD_GUI=OFF
cmake --build cmake-build-cli --target LumenRenderer --parallel
```

## 渲染光场与重聚焦

要快速验证渲染流程，可以先将每个视角的分辨率设为 64×64，再用同一份光场分别在三个深度重聚焦。

请在仓库根目录的直接子目录中运行 `render`，以便程序通过 `../models/cornellbox` 找到场景模型。重复运行会覆盖工作目录中的同名预览图。

```sh
(
  cd cmake-build-cli || exit 1
  ./LumenRenderer render sample.bin 64 64
  ./LumenRenderer refocus 900 sample.bin focus-900.ppm
  ./LumenRenderer refocus 1100 sample.bin focus-1100.ppm
  ./LumenRenderer refocus 1359 sample.bin focus-1359.ppm
)
```

运行结束后，检查 `cmake-build-cli/` 目录中是否生成了以下文件。

- 光场数据文件 `sample.bin`
- 49 张视角预览图，从 `view_0.ppm` 到 `view_48.ppm`
- 3 张内容不同的 64×64 重聚焦图像，文件名为 `focus-*.ppm`

### 命令参数

- `render [file [width height]]` 默认将光场保存到 `lightfield.bin`，每个视角的默认分辨率为 784×784。[Renderer.cpp](Renderer.cpp) 中的相机阵列为 7×7，相邻相机间距为 16，每像素采样 16 次。
- `refocus <depth> [file] [output]` 要求焦点深度为有限正数，默认读取 `lightfield.bin` 并输出 `refocused.ppm`。程序通过双线性插值对各视角进行移位采样，再叠加求平均。只要输入和输出路径有效，就可以在任意目录运行该命令。

光场文件保存线性 RGB 数据。输出 PPM 图像时，程序先将各通道的值限制在 [0, 1] 范围内，再取 0.6 次幂，最后量化为 8 位整数。

## 构建图形界面（GUI，可选）

GUI 默认关闭。请先安装 GLFW 3 开发包，确保 CMake 能找到 `glfw3`。仓库已在 `external/glad` 中包含 GLAD，Dear ImGui 则通过 Git 子模块引入。运行 GUI 需要支持 OpenGL 3.3 Core 的图形环境。

```sh
git submodule update --init external/imgui
cmake -S . -B cmake-build-gui -DLUMEN_BUILD_GUI=ON
cmake --build cmake-build-gui --target LumenRendererGUI --parallel
(cd cmake-build-gui && ./LumenRendererGUI)
```

在 **LumenRenderer Controls** 面板中拖动 **Test Value** 滑块，检查 **Current value** 显示的数值是否随之变化。该滑块仅用于测试界面交互。当前 GUI 尚未加载 `lightfield.bin`，也不支持调节焦点深度。

## 光场文件格式

光场文件由 32 字节的文件头和像素数据组成。所有数值均采用小端字节序存储，文件中不含编译器为结构体对齐而插入的填充字节。

| 字节偏移 | 类型 | 内容 |
| --- | --- | --- |
| 0–7 | 8 字节 | 文件标识 `LUMENLF\0` |
| 8–11 | `uint32` | 版本号，当前为 1 |
| 12–19 | 2 个 `uint32` | 单个视角的图像宽度、高度 |
| 20–23 | `uint32` | 方形相机阵列每边的相机数量 |
| 24–31 | 2 个 `float32` | 相机间距、视场角（度） |

像素数据按相机顺序存储，外层遍历 `v`，内层遍历 `u`。每个视角的像素按行排列，每个像素依次保存 R、G、B 三个 IEEE 754 单精度浮点数。

加载器会校验文件标识、版本号、图像和阵列尺寸、文件长度，以及相机间距、视场角和 RGB 值是否为有限数。相机间距必须非负，视场角必须大于 0° 且小于 180°。如果像素数据超过 512 MiB，加载器会在分配像素缓冲区前拒绝加载。
