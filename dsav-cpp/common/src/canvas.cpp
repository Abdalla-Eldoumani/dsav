/**
 * @file canvas.cpp
 * @brief Implementation of the shared drawing area
 */

#include "canvas.hpp"
#include "color_scheme.hpp"
#include <algorithm>
#include <cfloat>
#include <cstdio>

namespace dsav {

static constexpr float MARGIN = 40.0f;
static constexpr float TEXT_INSET = 12.0f;

void Canvas::begin(const glm::vec2& topLeft, const glm::vec2& bottomRight) {
    ImVec2 corner = ImGui::GetCursorScreenPos();
    ImVec2 available = ImGui::GetContentRegionAvail();
    m_origin = glm::vec2(corner.x, corner.y);
    m_size = glm::max(glm::vec2(available.x, available.y), glm::vec2(1.0f));

    ImGui::GetWindowDrawList()->AddRectFilled(
        corner,
        ImVec2(corner.x + m_size.x, corner.y + m_size.y),
        ImGui::ColorConvertFloat4ToU32(colors::toImGui(colors::mocha::mantle))
    );

    // A button, so a drag that starts here moves the drawing and not the window
    ImGui::InvisibleButton("canvas", ImVec2(m_size.x, m_size.y));
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsItemActive()) {
        m_pan += glm::vec2(io.MouseDelta.x, io.MouseDelta.y);
    }
    if (ImGui::IsItemHovered()) {
        if (io.KeyCtrl) {
            // Whatever is under the cursor stays under it
            float zoom = std::clamp(m_zoom + io.MouseWheel * 0.1f, 0.3f, 3.0f);
            glm::vec2 cursor = glm::vec2(io.MousePos.x, io.MousePos.y) - m_origin - m_size * 0.5f;
            m_pan = cursor - (cursor - m_pan) * (zoom / m_zoom);
            m_zoom = zoom;
        } else {
            m_pan += glm::vec2(io.MouseWheelH, io.MouseWheel) * 30.0f;
        }
    }

    glm::vec2 drawing = glm::max(bottomRight - topLeft, glm::vec2(1.0f));
    glm::vec2 room = glm::max(m_size - 2.0f * MARGIN, glm::vec2(1.0f));
    float fit = std::min({1.0f, room.x / drawing.x, room.y / drawing.y});
    glm::vec2 centre = (topLeft + bottomRight) * 0.5f;

    // Glide into a new size, so the drawing doesn't jump when a value joins it
    float step = m_placed ? std::min(1.0f, io.DeltaTime * 8.0f) : 1.0f;
    m_fit += (fit - m_fit) * step;
    m_centre += (centre - m_centre) * step;
    m_placed = true;
}

glm::vec2 Canvas::toScreen(const glm::vec2& point) const {
    return m_origin + m_size * 0.5f + m_pan + (point - m_centre) * scale();
}

void Canvas::draw(VisualElement box) const {
    box.position = toScreen(box.position);
    box.size *= scale();
    renderElement(ImGui::GetWindowDrawList(), box);
}

void Canvas::circle(const glm::vec2& centre, float radius, const glm::vec4& fill, const glm::vec4& border,
                    const char* label) const {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    glm::vec2 at = toScreen(centre);
    drawList->AddCircleFilled(ImVec2(at.x, at.y), radius * scale(),
                              ImGui::ColorConvertFloat4ToU32(colors::toImGui(fill)));
    drawList->AddCircle(ImVec2(at.x, at.y), radius * scale(),
                        ImGui::ColorConvertFloat4ToU32(colors::toImGui(border)), 0, 2.0f);
    write(centre, label, colors::textOn(fill));
}

void Canvas::line(const glm::vec2& from, const glm::vec2& to) const {
    renderLine(ImGui::GetWindowDrawList(), toScreen(from), toScreen(to), colors::semantic::edgeDefault, 2.0f);
}

void Canvas::write(const glm::vec2& centre, const char* text, const glm::vec4& color) const {
    float size = ImGui::GetFontSize() * std::clamp(scale(), 0.8f, 2.5f);
    ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
    glm::vec2 at = toScreen(centre) - glm::vec2(extent.x, extent.y) * 0.5f;
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), size, ImVec2(at.x, at.y),
                                        ImGui::ColorConvertFloat4ToU32(colors::toImGui(color)), text);
}

void Canvas::caption(const char* text) const {
    ImGui::GetWindowDrawList()->AddText(
        ImVec2(m_origin.x + TEXT_INSET, m_origin.y + TEXT_INSET),
        ImGui::ColorConvertFloat4ToU32(colors::toImGui(colors::semantic::textPrimary)),
        text
    );
}

void Canvas::help() const {
    char text[96];
    std::snprintf(text, sizeof text, "Drag to pan, scroll to move, Ctrl+scroll to zoom (%d%%)",
                  static_cast<int>(m_zoom * 100.0f + 0.5f));
    ImGui::GetWindowDrawList()->AddText(
        ImVec2(m_origin.x + TEXT_INSET, m_origin.y + m_size.y - TEXT_INSET - ImGui::GetTextLineHeight()),
        ImGui::ColorConvertFloat4ToU32(colors::toImGui(colors::mocha::overlay2)),
        text
    );
}

void Canvas::resetView() {
    m_pan = glm::vec2(0.0f);
    m_zoom = 1.0f;
    m_placed = false;
}

} // namespace dsav
