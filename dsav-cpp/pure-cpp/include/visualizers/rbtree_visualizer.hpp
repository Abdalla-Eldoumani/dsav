/**
 * @file rbtree_visualizer.hpp
 * @brief Visualizer for Red-Black Tree data structure
 */

#pragma once

#include "visualizer.hpp"
#include "data_structures/red_black_tree.hpp"
#include "animation.hpp"
#include "canvas.hpp"
#include "visualizers/tree_view.hpp"
#include "color_scheme.hpp"
#include <vector>
#include <functional>
#include <string>

namespace dsav {

/**
 * @brief Interactive visualizer for Red-Black Tree data structure
 *
 * Nodes are filled with their own colour. An insert or a delete plays one
 * repair after the other, and the panel gives the reason for each.
 */
class RBTreeVisualizer : public IVisualizer {
public:
    /**
     * @brief Construct an RB tree visualizer
     */
    RBTreeVisualizer();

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
    std::string getName() const override { return "Red-Black Tree"; }
    bool isAnimating() const override;
    bool isPaused() const override;

    // RB tree-specific operations (with animation)
    void insertValue(int value);
    void deleteValue(int value);
    void searchValue(int value);
    void traverseInorder();
    void initializeRandom(size_t count);

private:
    /** The arrangement the tree has now */
    TreeShape currentShape() const;

    /** Change the tree, then play every repair that took, with its reason */
    void playChange(const std::function<void()>& change);

    /** Show the tree as it is, with nothing left to play */
    void showAtOnce(const std::string& status);

    /** Queue a status for when the animations before it are done */
    void say(const std::string& status);

    // Data
    RedBlackTree<int> m_rbTree;                       ///< Underlying RB tree data structure
    AnimationController m_animator;                   ///< Animation controller
    Canvas m_canvas;                                  ///< Where the drawing sits in the window
    TreeView m_view{m_animator};                      ///< The nodes and edges on screen

    /** A repair the tree made: the reason, and the shape it started from */
    struct Repair {
        std::string reason;
        TreeShape before;
    };
    std::vector<Repair> m_repairs;                    ///< Repairs of the last insert or delete
    size_t m_told = 0;                                ///< How many of them the panel shows so far

    // UI state
    std::string m_statusText;                         ///< Current status message
    int m_inputValue = 0;                             ///< Value for insert/search
    float m_speed = 1.0f;                             ///< Animation speed multiplier
    int m_initCount = 10;                             ///< Number of nodes for random initialization
    bool m_showNIL = true;                            ///< Show NIL leaf nodes
    bool m_showCaseExplanation = true;                ///< Show case explanation panel

    // Operation mode
    enum class OperationMode {
        Insert,
        Delete,
        Search,
        TraverseInorder,
        Initialize
    };
    OperationMode m_currentMode = OperationMode::Insert;
};

} // namespace dsav
