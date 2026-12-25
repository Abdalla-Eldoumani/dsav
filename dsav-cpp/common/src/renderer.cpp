/**
 * @file renderer.cpp
 * @brief Implementation of rendering utilities
 */

#include "renderer.hpp"
#include "color_scheme.hpp"
#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace dsav {

void renderElement(ImDrawList* drawList, const VisualElement& elem, const ImVec2& offset) {
    if (!drawList) return;

    // Calculate screen position with offset and scale
    ImVec2 min = ImVec2(
        elem.position.x * elem.scale + offset.x,
        elem.position.y * elem.scale + offset.y
    );
    ImVec2 max = ImVec2(
        min.x + elem.size.x * elem.scale,
        min.y + elem.size.y * elem.scale
    );

    // Convert colors to ImGui format
    ImU32 fillColor = ImGui::ColorConvertFloat4ToU32(colors::toImGui(elem.color));
    ImU32 borderCol = ImGui::ColorConvertFloat4ToU32(colors::toImGui(elem.borderColor));

    // Draw rounded rectangle background
    drawList->AddRectFilled(min, max, fillColor, elem.cornerRadius);

    // Draw border
    if (elem.borderWidth > 0.0f) {
        drawList->AddRect(min, max, borderCol, elem.cornerRadius, 0, elem.borderWidth);
    }

    // Text grows and shrinks with the box, within what can still be read
    ImFont* font = ImGui::GetFont();
    float fontSize = std::clamp((max.y - min.y) * 0.3f, ImGui::GetFontSize() * 0.8f, ImGui::GetFontSize() * 2.5f);
    auto write = [&](const std::string& text, bool below, const glm::vec4& color) {
        ImVec2 size = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str());
        ImVec2 pos((min.x + max.x - size.x) * 0.5f, below ? max.y + 4.0f : (min.y + max.y - size.y) * 0.5f);
        drawList->AddText(font, fontSize, pos, ImGui::ColorConvertFloat4ToU32(colors::toImGui(color)), text.c_str());
    };
    if (!elem.label.empty()) write(elem.label, false, colors::textOn(elem.color));
    if (!elem.sublabel.empty()) write(elem.sublabel, true, colors::semantic::textSecondary);

    // Optional: Draw highlight glow effect
    if (elem.isHighlighted) {
        float glowRadius = elem.cornerRadius + 4.0f;
        ImVec2 glowMin = ImVec2(min.x - 2.0f, min.y - 2.0f);
        ImVec2 glowMax = ImVec2(max.x + 2.0f, max.y + 2.0f);
        ImU32 glowColor = ImGui::ColorConvertFloat4ToU32(
            colors::toImGui(colors::withAlpha(colors::semantic::highlight, 0.5f))
        );
        drawList->AddRect(glowMin, glowMax, glowColor, glowRadius, 0, 2.0f);
    }
}

VisualElement emptySlot(const glm::vec2& position, const glm::vec2& size) {
    VisualElement slot;
    slot.position = position;
    slot.size = size;
    slot.color = colors::withAlpha(colors::mocha::surface1, 0.3f);
    slot.borderColor = colors::withAlpha(colors::mocha::overlay0, 0.5f);
    slot.borderWidth = 1.0f;
    return slot;
}

void renderLine(ImDrawList* drawList, const glm::vec2& start, const glm::vec2& end,
                const glm::vec4& color, float thickness) {
    if (!drawList) return;

    ImVec2 p1 = ImVec2(start.x, start.y);
    ImVec2 p2 = ImVec2(end.x, end.y);
    ImU32 col = ImGui::ColorConvertFloat4ToU32(colors::toImGui(color));

    drawList->AddLine(p1, p2, col, thickness);
}

void renderArrow(ImDrawList* drawList, const glm::vec2& start, const glm::vec2& end,
                 const glm::vec4& color, float thickness, float arrowSize) {
    if (!drawList) return;

    ImVec2 p1 = ImVec2(start.x, start.y);
    ImVec2 p2 = ImVec2(end.x, end.y);
    ImU32 col = ImGui::ColorConvertFloat4ToU32(colors::toImGui(color));

    // Draw line
    drawList->AddLine(p1, p2, col, thickness);

    // Calculate arrow head
    float dx = end.x - start.x;
    float dy = end.y - start.y;
    float length = std::sqrt(dx * dx + dy * dy);

    if (length > 0.0f) {
        // Normalize direction
        dx /= length;
        dy /= length;

        // Perpendicular vector
        float px = -dy;
        float py = dx;

        // Arrow head points
        ImVec2 arrowTip = p2;
        ImVec2 arrowLeft = ImVec2(
            p2.x - dx * arrowSize + px * (arrowSize * 0.5f),
            p2.y - dy * arrowSize + py * (arrowSize * 0.5f)
        );
        ImVec2 arrowRight = ImVec2(
            p2.x - dx * arrowSize - px * (arrowSize * 0.5f),
            p2.y - dy * arrowSize - py * (arrowSize * 0.5f)
        );

        // Draw filled triangle for arrow head
        drawList->AddTriangleFilled(arrowTip, arrowLeft, arrowRight, col);
    }
}

} // namespace dsav
