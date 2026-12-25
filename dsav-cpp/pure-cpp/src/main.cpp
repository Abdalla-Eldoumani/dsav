/**
 * @file main.cpp
 * @brief Entry point for DSAV Pure C++ version
 *
 * Initializes GLFW window, OpenGL context, and Dear ImGui, then runs the main application loop.
 */

#include <algorithm>
#include <iostream>
#include <memory>

// OpenGL and windowing
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE  // Tell GLFW not to include OpenGL headers (we use GLAD)
#include <GLFW/glfw3.h>

// Dear ImGui
#include <imgui.h>
#include <imgui_internal.h>  // DockBuilder
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

// DSAV common library
#include "color_scheme.hpp"
#include "renderer.hpp"
#include "animation.hpp"
#include "ui_components.hpp"

// DSAV visualizers
#include "visualizers/stack_visualizer.hpp"
#include "visualizers/queue_visualizer.hpp"
#include "visualizers/array_visualizer.hpp"
#include "visualizers/linked_list_visualizer.hpp"
#include "visualizers/bst_visualizer.hpp"
#include "visualizers/rbtree_visualizer.hpp"
#include "visualizers/sorting_visualizer.hpp"
#include "visualizers/searching_visualizer.hpp"

// GLM for math
#include <glm/glm.hpp>

// ===== Application Configuration =====

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 800;
constexpr float SIDEBAR_WIDTH = 205.0f;
constexpr float CONTROLS_WIDTH = 330.0f;
constexpr const char* WINDOW_TITLE = "DSAV - Data Structures & Algorithms Visualizer";
constexpr const char* GLSL_VERSION = "#version 330 core";

// ===== Forward Declarations =====

static void glfwErrorCallback(int error, const char* description);
static void glfwFramebufferSizeCallback(GLFWwindow* window, int width, int height);
static void glfwKeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

// ===== Application State =====

struct ApplicationState {
    bool showSidebar = true;
    bool showVisualization = true;

    // Current visualizer
    std::unique_ptr<dsav::IVisualizer> currentVisualizer;
};

// ===== Layout =====

// Sidebar, drawing and controls side by side. This is only the first layout:
// ImGui saves what the user makes of it in imgui.ini
static void dockPanels(ImGuiID dockspace, const ImVec2& size) {
    if (ImGui::DockBuilderGetNode(dockspace)) return;

    ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockspace, size);
    ImGuiID middle = dockspace;
    ImGuiID left = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Left, SIDEBAR_WIDTH / size.x, nullptr, &middle);
    ImGuiID right = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Right, CONTROLS_WIDTH / (size.x - SIDEBAR_WIDTH),
                                                nullptr, &middle);
    ImGui::DockBuilderDockWindow("Views", left);
    ImGui::DockBuilderDockWindow("Visualization", middle);
    ImGui::DockBuilderDockWindow("###Controls", right);
    ImGui::DockBuilderFinish(dockspace);
}

// ===== Views =====

struct View {
    const char* name;       // what the view's getName() returns
    std::unique_ptr<dsav::IVisualizer> (*open)();
};

template <typename Visualizer>
static std::unique_ptr<dsav::IVisualizer> open() {
    return std::make_unique<Visualizer>();
}

static const View structures[] = {
    {"Array", open<dsav::ArrayVisualizer>},
    {"Stack", open<dsav::StackVisualizer>},
    {"Queue", open<dsav::QueueVisualizer>},
    {"Linked List", open<dsav::LinkedListVisualizer>},
    {"Binary Search Tree", open<dsav::BSTVisualizer>},
    {"Red-Black Tree", open<dsav::RBTreeVisualizer>},
};

static const View algorithms[] = {
    {"Sorting Algorithms", open<dsav::SortingVisualizer>},
    {"Search Algorithms", open<dsav::SearchingVisualizer>},
};

// A sidebar button, lit while its view is the open one
static void offerView(ApplicationState& state, const View& view) {
    const ImVec2 fullWidth(-1, 0);
    bool isOpen = state.currentVisualizer->getName() == view.name;
    if (isOpen ? dsav::ui::ButtonPrimary(view.name, fullWidth) : ImGui::Button(view.name, fullWidth)) {
        state.currentVisualizer = view.open();
    }
}

// ===== Main Function =====

int main() {
    std::cout << "DSAV - Data Structures & Algorithms Visualizer\n";
    std::cout << "Pure C++ Version with OpenGL\n";
    std::cout << "==============================================\n\n";

    // ===== 1. Initialize GLFW =====

    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return 1;
    }

    // Set OpenGL version (3.3 Core Profile)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);  // Required on Mac
    #endif

    // Enable MSAA (anti-aliasing)
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Create window, no larger than the screen
    int left = 0, top = 0, width = WINDOW_WIDTH, height = WINDOW_HEIGHT;
    if (GLFWmonitor* monitor = glfwGetPrimaryMonitor()) {
        glfwGetMonitorWorkarea(monitor, &left, &top, &width, &height);
    }
    GLFWwindow* window = glfwCreateWindow(std::min(width, WINDOW_WIDTH), std::min(height, WINDOW_HEIGHT),
                                          WINDOW_TITLE, nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  // Enable vsync

    // Set callbacks
    glfwSetFramebufferSizeCallback(window, glfwFramebufferSizeCallback);
    glfwSetKeyCallback(window, glfwKeyCallback);

    // ===== 2. Initialize GLAD =====

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Print OpenGL version
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << "\n";
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << "\n";
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << "\n\n";

    // Enable OpenGL features
    glEnable(GL_MULTISAMPLE);  // MSAA
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ===== 3. Initialize Dear ImGui =====

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // Enable docking and viewports
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup ImGui style
    ImGui::StyleColorsDark();
    dsav::colors::applyImGuiTheme();  // Apply Catppuccin Mocha theme

    // When viewports are enabled, tweak WindowRounding/WindowBg for platform windows
    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(GLSL_VERSION);

    // Load fonts (optional - use default for now)
    // TODO: Load custom fonts from assets/fonts/

    std::cout << "Initialization complete!\n";
    std::cout << "Press ESC to exit\n\n";

    // ===== 4. Application State =====

    ApplicationState appState;

    // Open on a sort that is already running
    auto sorting = std::make_unique<dsav::SortingVisualizer>();
    sorting->play();
    appState.currentVisualizer = std::move(sorting);

    // ===== 5. Main Loop =====

    // Track delta time
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        // Poll events
        glfwPollEvents();

        // Start new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_R, ImGuiInputFlags_RouteGlobal)) {
            appState.currentVisualizer->reset();
        }

        // Update visualizer
        if (appState.currentVisualizer) {
            appState.currentVisualizer->update(deltaTime);
        }

        // ===== Setup Dockspace =====

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar
            | ImGuiWindowFlags_NoDocking
            | ImGuiWindowFlags_NoTitleBar
            | ImGuiWindowFlags_NoCollapse
            | ImGuiWindowFlags_NoResize
            | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoBringToFrontOnFocus
            | ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

        ImGui::Begin("DockSpaceWindow", nullptr, window_flags);
        ImGui::PopStyleVar(3);

        // Create dockspace
        ImGuiID dockspace_id = ImGui::GetID("MainDockSpace");
        dockPanels(dockspace_id, viewport->Size);
        ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

        // ===== Menu Bar =====

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Reset", "Ctrl+R")) {
                    appState.currentVisualizer->reset();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "ESC")) {
                    glfwSetWindowShouldClose(window, true);
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View")) {
                ImGui::MenuItem("Sidebar", nullptr, &appState.showSidebar);
                ImGui::MenuItem("Visualization", nullptr, &appState.showVisualization);
                ImGui::EndMenu();
            }

            ImGui::EndMenuBar();
        }

        ImGui::End();  // DockSpaceWindow

        // ===== Sidebar =====

        if (appState.showSidebar) {
            ImGui::Begin("Views", &appState.showSidebar);

            const ImVec4 heading = dsav::colors::toImGui(dsav::colors::semantic::textSecondary);
            ImGui::TextColored(heading, "Data structures");
            for (const auto& view : structures) offerView(appState, view);
            ImGui::Spacing();
            ImGui::TextColored(heading, "Algorithms");
            for (const auto& view : algorithms) offerView(appState, view);

            ImGui::End();
        }

        // ===== Main Visualization Area =====

        if (appState.showVisualization) {
            ImGui::Begin("Visualization", &appState.showVisualization);

            if (appState.currentVisualizer) {
                appState.currentVisualizer->renderVisualization();
            } else {
                ImGui::TextColored(
                    dsav::colors::toImGui(dsav::colors::semantic::textSecondary),
                    "No visualizer selected. Choose a data structure from the sidebar."
                );
            }

            ImGui::End();
        }

        // ===== Visualizer Controls =====

        // Let the visualizer render its own control panel
        if (appState.currentVisualizer) {
            appState.currentVisualizer->renderControls();
        }

        // ===== Rendering =====

        ImGui::Render();

        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);

        // Clear with Catppuccin Mocha background color
        glClearColor(
            dsav::colors::mocha::base.r,
            dsav::colors::mocha::base.g,
            dsav::colors::mocha::base.b,
            dsav::colors::mocha::base.a
        );
        glClear(GL_COLOR_BUFFER_BIT);

        // Render ImGui
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Update and render additional Platform Windows
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            GLFWwindow* backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_current_context);
        }

        glfwSwapBuffers(window);
    }

    // ===== 6. Cleanup =====

    std::cout << "\nShutting down...\n";

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    std::cout << "Goodbye!\n";

    return 0;
}

// ===== GLFW Callbacks =====

static void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << "\n";
}

static void glfwFramebufferSizeCallback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

static void glfwKeyCallback(GLFWwindow* window, int key, int, int action, int) {
    // ESC to close, unless it is closing a menu or leaving a text field
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        bool menuOpen = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
        if (!menuOpen && !ImGui::GetIO().WantTextInput) {
            glfwSetWindowShouldClose(window, true);
        }
    }

    // F11 for fullscreen toggle
    if (key == GLFW_KEY_F11 && action == GLFW_PRESS) {
        static bool isFullscreen = false;
        static int windowed_x, windowed_y, windowed_width, windowed_height;

        if (!isFullscreen) {
            // Save windowed position and size
            glfwGetWindowPos(window, &windowed_x, &windowed_y);
            glfwGetWindowSize(window, &windowed_width, &windowed_height);

            // Switch to fullscreen
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);
            glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        } else {
            // Switch back to windowed
            glfwSetWindowMonitor(window, nullptr, windowed_x, windowed_y, windowed_width, windowed_height, 0);
        }

        isFullscreen = !isFullscreen;
    }
}
