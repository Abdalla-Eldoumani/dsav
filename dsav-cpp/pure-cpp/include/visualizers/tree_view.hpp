/**
 * @file tree_view.hpp
 * @brief The nodes and edges that both tree visualizers draw
 */

#pragma once

#include "animation.hpp"
#include "canvas.hpp"
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace dsav {

/** Where one node belongs, its colour, and what it hangs from */
struct TreePlace {
    glm::vec2 position;
    glm::vec4 color;
    std::optional<int> parent;
    bool hasLeft;
    bool hasRight;
};

/** One arrangement of a tree, by value */
using TreeShape = std::map<int, TreePlace>;

/**
 * @brief Read the arrangement of a tree
 *
 * Every value gets its own column in sorted order, so no two nodes overlap and
 * a rotation only moves nodes up and down.
 *
 * @param fill Gives the colour of a node
 */
template <typename Node, typename Fill>
TreeShape shapeOf(const std::shared_ptr<Node>& root, Fill fill) {
    TreeShape shape;
    int column = 0;
    std::function<void(const std::shared_ptr<Node>&, int, std::optional<int>)> visit =
        [&](const std::shared_ptr<Node>& node, int depth, std::optional<int> parent) {
            if (!node) return;
            visit(node->left, depth + 1, node->data);
            shape[node->data] = {glm::vec2(column++ * 70.0f, depth * 80.0f), fill(*node), parent,
                                 node->left != nullptr, node->right != nullptr};
            visit(node->right, depth + 1, node->data);
        };
    visit(root, 0, std::nullopt);
    return shape;
}

/**
 * @brief Draws a tree and slides it from one shape to the next
 */
class TreeView {
public:
    explicit TreeView(AnimationController& animator) : m_animator(animator) {}

    /** Put every node in its place at once */
    void show(TreeShape shape);

    /** Queue a move to another shape. New nodes appear where they belong */
    void moveTo(TreeShape shape);

    /** Queue a node lighting up and going back to its own colour */
    void light(int value, const glm::vec4& color, float seconds, std::function<void()> onLit = nullptr);

    /** Queue a node changing colour and leaving */
    void remove(int value, const glm::vec4& color);

    /** @param leaves Draw the empty NIL leaves too */
    void render(Canvas& canvas, bool leaves) const;

private:
    /** A node as it is on screen, maybe halfway between two shapes */
    struct Drawn {
        glm::vec2 position;
        glm::vec4 color;
    };

    AnimationController& m_animator;
    std::map<int, Drawn> m_nodes;
    std::shared_ptr<const TreeShape> m_shape;   ///< The one whose edges are drawn
    std::shared_ptr<const TreeShape> m_last;    ///< The one the queue ends on
};

} // namespace dsav
