#include "gui/RefocusWorker.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/gl.h>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "LightField.hpp"
#include "Refocusing.hpp"
#include "global.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
void convertToRGB8(const std::vector<Vector3f>& image, std::vector<unsigned char>& rgb) {
    for (std::size_t i = 0; i < image.size(); i++) {
            rgb[i * 3] = static_cast<unsigned char>(255 * std::pow(clamp(0, 1, image[i].x), 0.6f));
            rgb[i * 3 + 1] = static_cast<unsigned char>(255 * std::pow(clamp(0, 1, image[i].y), 0.6f));
            rgb[i * 3 + 2] = static_cast<unsigned char>(255 * std::pow(clamp(0, 1, image[i].z), 0.6f));
    }
}

namespace {
const ImVec4 accent(0.39f, 0.84f, 0.77f, 1.0f);

void setupStyle()
{
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.FontSizeBase = 17.0f;
    style.WindowPadding = {16, 14};
    style.ItemSpacing = {12, 10};
    style.FramePadding = {10, 7};
    style.FrameRounding = 5;
    style.GrabRounding = 4;
    style.ChildRounding = 7;
    style.WindowBorderSize = 0;
    style.Colors[ImGuiCol_WindowBg] = {0.064f, 0.073f, 0.09f, 1};
    style.Colors[ImGuiCol_ChildBg] = {0.106f, 0.12f, 0.145f, 1};
    style.Colors[ImGuiCol_TextDisabled] = {0.64f, 0.69f, 0.75f, 1};
    style.Colors[ImGuiCol_FrameBg] = {0.16f, 0.20f, 0.24f, 1};
    style.Colors[ImGuiCol_FrameBgHovered] = {0.19f, 0.27f, 0.30f, 1};
    style.Colors[ImGuiCol_FrameBgActive] = {0.19f, 0.32f, 0.34f, 1};
    style.Colors[ImGuiCol_SliderGrab] = accent;
    style.Colors[ImGuiCol_SliderGrabActive] = {0.54f, 0.95f, 0.87f, 1};
}

bool drawWorkspace(const LightField& field, GLuint texture, float& depth, double elapsedMs)
{
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("LumenRenderer Controls", nullptr, ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::TextColored(accent, "LumenRenderer");
    ImGui::SameLine();
    ImGui::TextDisabled("/  Light Field Camera");

    const ImVec2 space = ImGui::GetContentRegionAvail();
    const auto gap = ImGui::GetStyle().ItemSpacing;
    const float height = std::max(1.0f, space.y - ImGui::GetTextLineHeightWithSpacing());
    const bool wide = space.x >= 650;
    const float panelWidth = std::clamp(space.x * 0.19f, 300.0f, 380.0f);
    const float panelHeight = wide ? height : std::min(138.0f, height * 0.45f);
    const ImVec2 previewSize(wide ? space.x - panelWidth - gap.x : 0,
                             wide ? height : std::max(1.0f, height - panelHeight - gap.y));

    float scale = 0;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.035f, 0.04f, 0.05f, 1));
    if (ImGui::BeginChild("Preview", previewSize, ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        const auto area = ImGui::GetContentRegionAvail();
        // 只调整显示尺寸，保留原始纹理和光场分辨率。
        scale = std::max(0.0f, std::min(area.x / field.width, area.y / field.height));
        if (scale > 0) {
            const ImVec2 size(field.width * scale, field.height * scale);
            const auto origin = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos({origin.x + (area.x - size.x) * 0.5f,
                                       origin.y + (area.y - size.y) * 0.5f});
            ImGui::Image(static_cast<ImTextureID>(texture), size);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    if (wide)
        ImGui::SameLine();
    ImGui::BeginChild("Controls", {0, panelHeight}, ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::TextColored(accent, "FOCUS DEPTH");
    ImGui::SetNextItemWidth(-1);
    const bool changed = ImGui::SliderFloat("##FocusDepth", &depth, 100, 1500, "%.1f",
                                            ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("Refocus time");
    ImGui::SameLine();
    ImGui::Text("%.2f ms", elapsedMs);
    if (wide) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextColored(accent, "LIGHT FIELD");
        ImGui::Text("Resolution    %d x %d", field.width, field.height);
        ImGui::Text("Camera grid   %d x %d", field.gridSize, field.gridSize);
        ImGui::Text("Spacing       %.2f", field.spacing);
        ImGui::Text("FOV           %.1f deg", field.fov);
    }
    ImGui::EndChild();
    ImGui::TextDisabled("Fit  %.0f%%   /   Linear", scale * 100);
    ImGui::End();
    return changed;
}
} // namespace

int main(int argc, char** argv)
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window =
        glfwCreateWindow(800, 600, "LumenRenderer GUI", nullptr, nullptr);

    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSwapInterval(1);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    setupStyle();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    const auto field = loadLightField("lightfield.bin");
    RefocusWorker worker(field);
    float focusDepth = 800.0f;
    double refocusTimeMs = 0;
    const auto timedRefocus = [&]() {
        const auto start = std::chrono::steady_clock::now();
        auto result = refocus(field.pixels, field.width, field.height, field.gridSize,
                              field.spacing, field.fov, focusDepth);
        refocusTimeMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        return result;
    };
    auto image = timedRefocus();

    // 转换为opengl的rgb
    std::vector<unsigned char> rgb(3 * image.size()); 
    convertToRGB8(image,rgb);

    // 1. 声明一个变量，保存纹理编号
    GLuint texture;

    // 2. 生成一个纹理编号
    glGenTextures(1, &texture);

    // 3. 将它绑定为当前操作的二维纹理
    glBindTexture(GL_TEXTURE_2D, texture);

    // 4. 设置像素对齐方式
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // 5. 纹理上传
    glTexImage2D(
    GL_TEXTURE_2D,
    0,
    GL_RGB8,
    field.width,
    field.height,
    0,
    GL_RGB,
    GL_UNSIGNED_BYTE,
    rgb.data()
    );

    // 6. 纹理过滤
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // 1. Start a new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        if (drawWorkspace(field, texture, focusDepth, refocusTimeMs)) {
            worker.request(focusDepth);
        }
    
        if (worker.tryTakeResult(image, refocusTimeMs)) {
            convertToRGB8(image, rgb);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, field.width, field.height,
                            GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        }

        // 3. Generate ImGui draw data
        ImGui::Render();

        // 4. Clear the framebuffer
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        glClearColor(0.15f, 0.25f, 0.35f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 5. Draw ImGui using OpenGL
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // 6. Display the frame
        glfwSwapBuffers(window);
    }

    glDeleteTextures(1, &texture);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
