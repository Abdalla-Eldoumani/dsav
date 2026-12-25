/**
 * @file canvas.hpp
 * @brief The drawing area the visualizers share
 */

#pragma once

#include "renderer.hpp"
#include <glm/glm.hpp>
#include <imgui.h>

namespace dsav {

/**
 * @brief Fits a drawing to its window and lets the mouse move it
 *
 * A visualizer lays its drawing out in its own units. The canvas centres it,
 * shrinks it when it doesn't fit, and adds the user's pan and zoom on top.
 */
class Canvas {
public:
    /**
     * @brief Paint the background, read the mouse, and place the drawing
     *
     * @param topLeft Corner of everything the visualizer is about to draw
     * @param bottomRight The opposite corner
     */
    void begin(const glm::vec2& topLeft, const glm::vec2& bottomRight);

    /** Where a point of the drawing lands on screen */
    glm::vec2 toScreen(const glm::vec2& point) const;

    /** Screen pixels per unit of the drawing */
    float scale() const { return m_fit * m_zoom; }

    /** Draw a box whose position and size are in the drawing's units */
    void draw(VisualElement box) const;

    /** Draw a tree node, or the line between two of them */
    void circle(const glm::vec2& centre, float radius, const glm::vec4& fill, const glm::vec4& border,
                const char* label) const;
    void line(const glm::vec2& from, const glm::vec2& to) const;

    /** Write text centred on a point of the drawing */
    void write(const glm::vec2& centre, const char* text, const glm::vec4& color) const;

    /** Write a line along the top of the area, or the mouse help along the bottom */
    void caption(const char* text) const;
    void help() const;

    /** Undo the user's pan and zoom */
    void resetView();

private:
    glm::vec2 m_origin{0.0f};       ///< Corner of the area on screen
    glm::vec2 m_size{1.0f};         ///< Size of the area
    glm::vec2 m_centre{0.0f};       ///< Middle of the drawing, in its own units
    glm::vec2 m_pan{0.0f};
    float m_fit = 1.0f;             ///< Scale at which the drawing fits the area
    float m_zoom = 1.0f;
    bool m_placed = false;          ///< False until the drawing has been placed once
};

} // namespace dsav
