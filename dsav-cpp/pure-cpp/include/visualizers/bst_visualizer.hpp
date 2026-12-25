/**
 * @file bst_visualizer.hpp
 * @brief Visualizer for Binary Search Tree data structure
 *
 * Provides interactive visualization of BST operations with hierarchical tree layout.
 * Shows parent-child relationships with connecting lines and supports tree traversals.
 */

#pragma once

#include "visualizer.hpp"
#include "data_structures/binary_search_tree.hpp"
#include "animation.hpp"
#include "canvas.hpp"
#include "visualizers/tree_view.hpp"
#include "color_scheme.hpp"
#include <vector>
#include <string>

namespace dsav {

/**
 * @brief Interactive visualizer for Binary Search Tree data structure
 *
 * Features:
 * - Hierarchical tree layout with automatic positioning
 * - Lines connecting parent to child nodes
 * - Smooth animations for insert/delete/search operations
 * - Tree traversal animations (inorder, preorder, postorder, level-order)
 * - Interactive controls for BST manipulation
 */
class BSTVisualizer : public IVisualizer {
public:
    /**
     * @brief Construct a BST visualizer
     */
    BSTVisualizer();

    // IVisualizer interface implementation
    void update(float deltaTime) override;
    void renderVisualization() override;
    void renderControls() override;
    void play() override;
    void pause() override;
    void step() override;
    void reset() override;
    void setSpeed(float speed) override;
    std::string getStatusText() const override;
    std::string getName() const override { return "Binary Search Tree"; }
    bool isAnimating() const override;
    bool isPaused() const override;

    // BST-specific operations (with animation)
    void insertValue(int value);
    void deleteValue(int value);
    void searchValue(int value);
    void traverseInorder();
    void traversePreorder();
    void traversePostorder();
    void traverseLevelOrder();
    void initializeRandom(size_t count);

private:
    /** The arrangement the tree has now */
    TreeShape currentShape() const;

    /** Light up the values in this order and list them in the status */
    void visit(const std::string& name, const std::vector<int>& order);

    /** Queue a status for when the animations before it are done */
    void say(const std::string& status);

    /**
     * @brief Collect nodes for traversal animation
     *
     * Different orderings based on traversal type
     */
    std::vector<int> collectTraversalOrder(const std::string& type);

    // Data
    BinarySearchTree<int> m_bst;                      ///< Underlying BST data structure
    AnimationController m_animator;                   ///< Animation controller
    Canvas m_canvas;                                  ///< Where the drawing sits in the window
    TreeView m_view{m_animator};                      ///< The nodes and edges on screen

    // UI state
    std::string m_statusText;                         ///< Current status message
    int m_inputValue = 0;                             ///< Value for insert/delete/search
    float m_speed = 1.0f;                             ///< Animation speed multiplier
    int m_initCount = 10;                             ///< Number of nodes for random initialization

    // Operation mode
    enum class OperationMode {
        Insert,
        Delete,
        Search,
        TraverseInorder,
        TraversePreorder,
        TraversePostorder,
        TraverseLevelOrder,
        Initialize
    };
    OperationMode m_currentMode = OperationMode::Insert;
};

} // namespace dsav
