#include "vendor/imgui.h"
#include "vendor/backends/imgui_impl_glfw.h"
#include "vendor/backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include "ide.hpp"

// ─────────────────────────────────────────────────────────────────────────────
//  Neon/Void theme
//  Background: near-black with a slight blue tint.
//  Primary text: neon cyan.  Secondary/dim: muted teal.
// ─────────────────────────────────────────────────────────────────────────────
static void applyErisTheme() {
    ImGuiStyle& s = ImGui::GetStyle();

    s.WindowRounding   = 2.0f;
    s.FrameRounding    = 2.0f;
    s.PopupRounding    = 2.0f;
    s.ScrollbarRounding = 2.0f;
    s.GrabRounding     = 2.0f;
    s.TabRounding      = 2.0f;
    s.FramePadding     = {6, 3};
    s.ItemSpacing      = {8, 4};

    ImVec4* c = s.Colors;

    c[ImGuiCol_WindowBg]          = {0.02f, 0.02f, 0.06f, 1.00f};
    c[ImGuiCol_ChildBg]           = {0.03f, 0.03f, 0.08f, 1.00f};
    c[ImGuiCol_PopupBg]           = {0.04f, 0.04f, 0.10f, 0.98f};
    c[ImGuiCol_Border]            = {0.10f, 0.30f, 0.40f, 0.60f};
    c[ImGuiCol_BorderShadow]      = {0.00f, 0.00f, 0.00f, 0.00f};

    c[ImGuiCol_Text]              = {0.00f, 1.00f, 0.80f, 1.00f};  // neon cyan
    c[ImGuiCol_TextDisabled]      = {0.00f, 0.50f, 0.40f, 1.00f};

    c[ImGuiCol_FrameBg]           = {0.06f, 0.06f, 0.14f, 1.00f};
    c[ImGuiCol_FrameBgHovered]    = {0.08f, 0.20f, 0.24f, 1.00f};
    c[ImGuiCol_FrameBgActive]     = {0.10f, 0.30f, 0.36f, 1.00f};

    c[ImGuiCol_TitleBg]           = {0.02f, 0.02f, 0.06f, 1.00f};
    c[ImGuiCol_TitleBgActive]     = {0.04f, 0.14f, 0.20f, 1.00f};
    c[ImGuiCol_TitleBgCollapsed]  = {0.02f, 0.02f, 0.06f, 0.60f};

    c[ImGuiCol_MenuBarBg]         = {0.03f, 0.03f, 0.09f, 1.00f};
    c[ImGuiCol_ScrollbarBg]       = {0.02f, 0.02f, 0.06f, 1.00f};
    c[ImGuiCol_ScrollbarGrab]     = {0.10f, 0.30f, 0.36f, 1.00f};
    c[ImGuiCol_ScrollbarGrabHovered] = {0.14f, 0.44f, 0.52f, 1.00f};
    c[ImGuiCol_ScrollbarGrabActive]  = {0.18f, 0.60f, 0.70f, 1.00f};

    c[ImGuiCol_CheckMark]         = {0.00f, 1.00f, 0.80f, 1.00f};
    c[ImGuiCol_SliderGrab]        = {0.00f, 0.80f, 0.64f, 1.00f};
    c[ImGuiCol_SliderGrabActive]  = {0.00f, 1.00f, 0.80f, 1.00f};

    c[ImGuiCol_Button]            = {0.06f, 0.18f, 0.24f, 1.00f};
    c[ImGuiCol_ButtonHovered]     = {0.08f, 0.28f, 0.36f, 1.00f};
    c[ImGuiCol_ButtonActive]      = {0.10f, 0.40f, 0.50f, 1.00f};

    c[ImGuiCol_Header]            = {0.06f, 0.20f, 0.28f, 1.00f};
    c[ImGuiCol_HeaderHovered]     = {0.08f, 0.30f, 0.40f, 1.00f};
    c[ImGuiCol_HeaderActive]      = {0.10f, 0.40f, 0.52f, 1.00f};

    c[ImGuiCol_Separator]         = {0.08f, 0.24f, 0.30f, 1.00f};
    c[ImGuiCol_ResizeGrip]        = {0.00f, 0.60f, 0.50f, 0.40f};
    c[ImGuiCol_ResizeGripHovered] = {0.00f, 0.80f, 0.66f, 0.70f};
    c[ImGuiCol_ResizeGripActive]  = {0.00f, 1.00f, 0.80f, 1.00f};

    c[ImGuiCol_Tab]               = {0.04f, 0.12f, 0.18f, 1.00f};
    c[ImGuiCol_TabHovered]        = {0.08f, 0.30f, 0.40f, 1.00f};
    c[ImGuiCol_TabActive]         = {0.08f, 0.26f, 0.34f, 1.00f};
    c[ImGuiCol_TabUnfocused]      = {0.02f, 0.06f, 0.10f, 1.00f};
    c[ImGuiCol_TabUnfocusedActive]= {0.06f, 0.18f, 0.26f, 1.00f};

    c[ImGuiCol_NavHighlight]      = {0.00f, 1.00f, 0.80f, 1.00f};
}

static void glfwErrorCallback(int error, const char* desc) {
    std::fprintf(stderr, "GLFW error %d: %s\n", error, desc);
}

int main(int argc, char** argv) {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) return 1;

    // Request OpenGL 3.3 Core so ImGui_ImplOpenGL3 is happy on modern drivers.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1400, 900, "Eris IDE", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  // vsync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load a monospace font for the editor.
    // Try a few common paths; fall back to the built-in font if none exist.
    bool fontLoaded = false;
    static const char* monoFonts[] = {
        "/usr/share/fonts/truetype/jetbrains-mono/JetBrainsMono-Regular.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "C:/Windows/Fonts/consola.ttf",
        nullptr
    };
    for (int i = 0; monoFonts[i]; ++i) {
        if (std::FILE* f = std::fopen(monoFonts[i], "rb")) {
            std::fclose(f);
            io.Fonts->AddFontFromFileTTF(monoFonts[i], 15.0f);
            fontLoaded = true;
            break;
        }
    }
    if (!fontLoaded) io.Fonts->AddFontDefault();

    applyErisTheme();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ── Construct IDE and optionally pre-load a file from argv[1] ─────────
    ErisIDE ide;
    if (argc >= 2) ide.loadFile(argv[1]);

    // ── Main loop ─────────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ide.render();

        ImGui::Render();

        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // ── Cleanup ───────────────────────────────────────────────────────────
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}