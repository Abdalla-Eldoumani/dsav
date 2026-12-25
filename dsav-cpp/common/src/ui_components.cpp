/**
 * @file ui_components.cpp
 * @brief Implementation of reusable UI components
 */

#include "ui_components.hpp"
#include "color_scheme.hpp"
#include <imgui.h>
#include <imgui_internal.h>  // DockBuilder
#include <algorithm>
#include <cstring>

namespace dsav::ui {

// The accents are light, so the label on them is dark
static bool filledButton(const char* label, const ImVec2& size, const glm::vec4& fill,
                         const glm::vec4& hovered, const glm::vec4& active) {
    ImGui::PushStyleColor(ImGuiCol_Button, colors::toImGui(fill));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colors::toImGui(hovered));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, colors::toImGui(active));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::toImGui(colors::textOn(fill)));

    bool clicked = ImGui::Button(label, size);

    ImGui::PopStyleColor(4);

    return clicked;
}

bool ButtonPrimary(const char* label, const ImVec2& size) {
    return filledButton(label, size, colors::semantic::buttonPrimary, colors::semantic::buttonHover,
                        colors::mocha::sapphire);
}

bool ButtonSuccess(const char* label, const ImVec2& size) {
    return filledButton(label, size, colors::semantic::success, colors::lighten(colors::semantic::success, 0.1f),
                        colors::darken(colors::semantic::success, 0.9f));
}

bool ButtonDanger(const char* label, const ImVec2& size) {
    return filledButton(label, size, colors::semantic::danger, colors::lighten(colors::semantic::danger, 0.1f),
                        colors::darken(colors::semantic::danger, 0.9f));
}

void PlaybackControls(bool isPaused,
                      std::function<void()> onPlay,
                      std::function<void()> onPause,
                      std::function<void()> onStep,
                      std::function<void()> onReset) {
    ImGui::BeginGroup();

    // Reset button
    if (ImGui::Button("Reset")) {
        if (onReset) onReset();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Reset to beginning");
    }

    ImGui::SameLine();

    // Play/Pause button
    if (isPaused) {
        if (ButtonSuccess("Play", ImVec2(60, 0))) {
            if (onPlay) onPlay();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Play animation");
        }
    } else {
        if (ImGui::Button("Pause", ImVec2(60, 0))) {
            if (onPause) onPause();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Pause animation");
        }
    }

    ImGui::SameLine();

    // Step button
    if (ImGui::Button("Step")) {
        if (onStep) onStep();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Finish the current animation, then wait");
    }

    ImGui::EndGroup();
}

bool SpeedSlider(float& speed, float minSpeed, float maxSpeed) {
    ImGui::Text("Speed:");
    ImGui::SameLine();

    ImGui::PushItemWidth(200.0f);
    bool changed = ImGui::SliderFloat("##speed", &speed, minSpeed, maxSpeed, "%.1fx");
    ImGui::PopItemWidth();

    return changed;
}

void StatusText(const char* text, const char* type) {
    glm::vec4 color = colors::semantic::textPrimary;

    // Choose color based on type
    if (strcmp(type, "success") == 0) {
        color = colors::semantic::success;
    } else if (strcmp(type, "warning") == 0) {
        color = colors::semantic::warning;
    } else if (strcmp(type, "error") == 0) {
        color = colors::semantic::danger;
    } else if (strcmp(type, "info") == 0) {
        color = colors::semantic::info;
    }

    // Always room for two lines, so the buttons below stay put
    float below = ImGui::GetCursorPosY() + ImGui::GetTextLineHeight() + ImGui::GetTextLineHeightWithSpacing();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextColored(colors::toImGui(color), "%s", text);
    ImGui::PopTextWrapPos();
    ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), below));
}

void Tooltip(const char* text) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(text);
        ImGui::EndTooltip();
    }
}

bool BeginPanel(const char* label) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors::toImGui(colors::semantic::panel));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);

    bool result = ImGui::BeginChild(label, ImVec2(0, 0), true);

    return result;
}

void EndPanel() {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

void SeparatorText(const char* label) {
    ImGui::Separator();
    ImGui::TextColored(colors::toImGui(colors::semantic::textSecondary), "%s", label);
    ImGui::Separator();
}

void DockPanels(ImGuiID dockspace, const ImVec2& size, const char* left, float leftWidth, const char* middle,
                const char* right, float rightWidth) {
    if (ImGui::DockBuilderGetNode(dockspace)) return;

    ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockspace, size);
    ImGuiID rest = dockspace;
    ImGui::DockBuilderDockWindow(left, ImGui::DockBuilderSplitNode(rest, ImGuiDir_Left, leftWidth / size.x,
                                                                   nullptr, &rest));
    if (right) {
        ImGui::DockBuilderDockWindow(right, ImGui::DockBuilderSplitNode(rest, ImGuiDir_Right,
                                                                        rightWidth / (size.x - leftWidth),
                                                                        nullptr, &rest));
    }
    ImGui::DockBuilderDockWindow(middle, rest);
    ImGui::DockBuilderFinish(dockspace);
}

} // namespace dsav::ui
