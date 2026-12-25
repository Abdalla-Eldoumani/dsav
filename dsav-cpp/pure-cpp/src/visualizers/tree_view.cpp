/**
 * @file tree_view.cpp
 * @brief Implementation of the shared tree drawing
 */

#include "visualizers/tree_view.hpp"
#include "color_scheme.hpp"

namespace dsav {

static constexpr float NODE_RADIUS = 25.0f;
static constexpr float LEAF_RADIUS = 9.0f;
static constexpr glm::vec2 LEAF_OFFSET(26.0f, 42.0f);
static constexpr float MOVE_TIME = 0.6f;

void TreeView::show(TreeShape shape) {
    m_shape = m_last = std::make_shared<const TreeShape>(std::move(shape));
    m_nodes.clear();
    for (const auto& [value, place] : *m_shape) {
        m_nodes[value] = {place.position, place.color};
    }
}

void TreeView::moveTo(TreeShape shape) {
    m_last = std::make_shared<const TreeShape>(std::move(shape));

    std::vector<Animation> moves;
    Animation edges;    // they switch over as the nodes set off
    edges.duration = MOVE_TIME;
    edges.updateFn = [this, next = m_last](float) { m_shape = next; };
    moves.push_back(edges);

    for (const auto& [value, place] : *m_last) {
        Drawn& node = m_nodes.try_emplace(value, Drawn{place.position, place.color}).first->second;
        moves.push_back(createMoveAnimation(node.position, place.position, MOVE_TIME));
        moves.push_back(createColorAnimation(node.color, place.color, MOVE_TIME));
    }
    m_animator.enqueueParallel(moves);
}

void TreeView::light(int value, const glm::vec4& color, float seconds, std::function<void()> onLit) {
    Drawn& node = m_nodes.at(value);
    Animation lit = createColorAnimation(node.color, color, seconds);
    lit.onComplete = std::move(onLit);
    m_animator.enqueue(lit);
    m_animator.enqueue(createColorAnimation(node.color, m_last->at(value).color, seconds));
}

void TreeView::remove(int value, const glm::vec4& color) {
    Animation leaving = createColorAnimation(m_nodes.at(value).color, color, 0.4f);
    leaving.onComplete = [this, value]() { m_nodes.erase(value); };
    m_animator.enqueue(leaving);
}

void TreeView::render(Canvas& canvas, bool leaves) const {
    glm::vec2 corner(0.0f);
    for (const auto& [value, place] : *m_shape) {
        corner = glm::max(corner, place.position);
    }
    const glm::vec2 border = glm::vec2(NODE_RADIUS) + LEAF_OFFSET;
    canvas.begin(-border * glm::vec2(1.0f, 0.5f), corner + border);

    for (const auto& [value, place] : *m_shape) {
        auto node = m_nodes.find(value);
        if (node == m_nodes.end()) continue;
        const glm::vec2 at = node->second.position;

        auto parent = place.parent ? m_nodes.find(*place.parent) : m_nodes.end();
        if (parent != m_nodes.end()) {
            canvas.line(parent->second.position, at);
        }
        for (float side : {-1.0f, 1.0f}) {
            if (!leaves || (side < 0.0f ? place.hasLeft : place.hasRight)) continue;
            const glm::vec2 leaf = at + LEAF_OFFSET * glm::vec2(side, 1.0f);
            canvas.line(at, leaf);
            canvas.circle(leaf, LEAF_RADIUS, colors::mocha::crust, colors::mocha::overlay0, "");
        }
    }

    for (const auto& [value, node] : m_nodes) {
        canvas.circle(node.position, NODE_RADIUS, node.color, colors::mocha::overlay2, std::to_string(value).c_str());
    }

    if (m_nodes.empty()) {
        canvas.caption("The tree is empty. Insert a value to start.");
    }
    canvas.help();
}

} // namespace dsav
