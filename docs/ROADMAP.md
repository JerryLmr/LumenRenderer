# LumenRenderer 路线图

## 当前项目 · Light Field Camera GUI

**Codex 验证（源码，`9eeae16`）**

CMake 使用 C++17。CLI 目标 `LumenRenderer` 已支持 CPU 路径追踪、保存光场和离线重聚焦。
`-DLUMEN_BUILD_GUI=ON` 可启用默认关闭的 `LumenRendererGUI`。该目标目前只编译 `gui/main.cpp`，链接 GLFW、GLAD 和 Dear ImGui，尚未接入光场代码。

**下一步**　在 GUI 目标中接入 `LightField.cpp` 和 `Refocusing.cpp`，先用同一份光场和固定深度对照 CLI 输出，再验证纹理显示。

### A — Minimal GUI · 用户报告已完成

- **目标与边界**　用 GLFW 创建窗口和 OpenGL 3.3 Core 上下文，用 GLAD 加载函数，初始化 Dear ImGui 的 GLFW 平台后端与 OpenGL3 渲染后端。不加载 `lightfield.bin`。
- **验收**　控制面板可见，拖动 `Test Value` 时数值随之更新，关闭窗口后进程正常退出。Codex 已核对初始化、事件循环和 GLFW 退出路径，未运行 GUI。源码未显式关闭 ImGui 后端或销毁 ImGui 上下文。
- **学习重点**　GLFW 上下文、ImGui 初始化和事件循环。

### B — Display a Fixed Refocused Image · 进行中

- **目标与边界**　启动时调用 `loadLightField("lightfield.bin")` 得到 `LightField`，将 `focusDepth` 固定为有限正数，调用一次 `refocus()`。只显示静态图像，不接入焦点交互。
- **数据路径**　沿用 CLI 的 `refocus(field.pixels, field.width, field.height, field.gridSize, field.spacing, field.fov, focusDepth)`。将返回的 `std::vector<Vector3f>` 按 `savePPM()` 的显示转换裁剪到 [0, 1]、取 0.6 次幂并量化为 RGB8，创建并上传 OpenGL 纹理，用 `ImGui::Image()` 显示。
- **验收**　与同数据、同深度的 CLI PPM 对照颜色、方向和宽高比。连续绘制多帧只计算一次，退出时在 OpenGL 上下文销毁前释放纹理和 ImGui 资源。
- **学习重点**　CPU RGB 缓冲区 → OpenGL 纹理 → 视口。

### C — Focus Depth Slider · 待开始

- **目标与边界**　用 `ImGui::SliderFloat()` 修改 `focusDepth`。仅在值变化时同步调用 `refocus()` 并更新纹理，暂不引入工作线程。
- **验收**　切换不同深度，与各自的 CLI 结果对照。记录图像尺寸、相机网格、重聚焦耗时及连续拖动时的卡顿情况，为 D 提供依据。
- **学习重点**　GUI 状态、参数变化和纹理更新。

### D — Asynchronous Refocusing · 条件性任务

- **触发条件**　仅当 C 的实测表明同步计算明显影响交互时启动。若已足够流畅，记录测量结果和跳过理由即可。
- **目标与边界**　工作线程负责重聚焦，GUI 继续处理事件和绘制。只保留最新待处理请求，丢弃过时结果。明确请求同步方式、结果缓冲区的移交时机及退出时的停止与回收顺序。
- **验收**　快速拖动时界面保持响应，任务不积压，停止后显示最后选定的深度。计算中关闭窗口也能安全回收线程和缓冲区。
- **学习重点**　线程同步、缓冲区所有权和任务生命周期。

## GUI 完成后 · Graphics Research Backlog

按兴趣、可行性和学习价值自由选题，无固定顺序或必做阶段。括号内为原有难度参考，不用于估算工期。

- **Rendering**　OptiX GPU Acceleration（1.5）、Volumetric Scattering（2.0）、Glints（3.0）。Interactive / Progressive Path Tracer 是可选工程方向，其他课题均可独立开展。
- **Simulation**　3D Fluid Simulation / PBF（2.5）、Melting / Phase Change Simulation（3.0）。

渲染研究可扩展 LumenRenderer，模拟项目可独立建仓。紧凑的实验平台可以随研究逐步形成，无需先搭建平台。

## 进度维护

- 只在本文件维护里程碑状态和简短下一步。根据代码或实际运行结果更新，区分“用户报告”和“Codex 验证”，注明验证范围。修改细节查 Git 提交和 diff，不另建进度日志。
- 每完成一个 Milestone，使用 Archify Skill 更新 docs/architecture/ 下的现有架构文档。根据最新源码和 ROADMAP.md 更新组件、调用关系、数据流及实现状态，保留已有布局和有效源码引用，重新执行 Validator 和浏览器检查，然后打开 HTML。不要修改业务代码。
