/**
 * @file bst_visualizer.cpp
 * @brief Implementation of BST visualizer
 */

#include "visualizers/bst_visualizer.hpp"
#include "ui_components.hpp"
#include <random>
#include <algorithm>

namespace dsav {

BSTVisualizer::BSTVisualizer() {
    reset();
}

void BSTVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void BSTVisualizer::renderVisualization() {
    m_view.render(m_canvas, false);
}

void BSTVisualizer::renderControls() {
    ImGui::Begin("Binary search tree###Controls");

    // Status
    ui::StatusText(m_statusText.c_str(), "info");
    ImGui::Separator();

    // Operation mode selection
    ImGui::Text("Operation Mode:");
    const char* modes[] = {
        "Insert",
        "Delete",
        "Search",
        "Traverse: Inorder",
        "Traverse: Preorder",
        "Traverse: Postorder",
        "Traverse: Level-order",
        "Initialize Random"
    };
    int currentModeIdx = static_cast<int>(m_currentMode);
    if (ImGui::Combo("##Mode", &currentModeIdx, modes, IM_ARRAYSIZE(modes))) {
        m_currentMode = static_cast<OperationMode>(currentModeIdx);
    }

    ImGui::Separator();

    // Input fields
    ImGui::Text("Parameters:");
    ImGui::PushItemWidth(150.0f);

    // Value input (for Insert, Delete, Search)
    if (m_currentMode == OperationMode::Insert ||
        m_currentMode == OperationMode::Delete ||
        m_currentMode == OperationMode::Search) {
        ImGui::InputInt("Value", &m_inputValue);
    }
    // Count input (for Initialize)
    else if (m_currentMode == OperationMode::Initialize) {
        ImGui::InputInt("Count (1-20)", &m_initCount);
        m_initCount = std::clamp(m_initCount, 1, 20);
    }

    ImGui::PopItemWidth();

    ImGui::Spacing();

    // Execute button
    ImGui::BeginDisabled(isAnimating());

    bool canExecute = true;
    std::string buttonLabel = "Execute";
    std::string tooltipText = "";

    switch (m_currentMode) {
        case OperationMode::Insert:
            buttonLabel = "Insert";
            tooltipText = "Insert value into BST";
            break;
        case OperationMode::Delete:
            buttonLabel = "Delete";
            tooltipText = "Delete value from BST";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::Search:
            buttonLabel = "Search";
            tooltipText = "Search for value in BST";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::TraverseInorder:
            buttonLabel = "Traverse Inorder";
            tooltipText = "Inorder traversal (Left-Root-Right)";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::TraversePreorder:
            buttonLabel = "Traverse Preorder";
            tooltipText = "Preorder traversal (Root-Left-Right)";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::TraversePostorder:
            buttonLabel = "Traverse Postorder";
            tooltipText = "Postorder traversal (Left-Right-Root)";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::TraverseLevelOrder:
            buttonLabel = "Traverse Level-order";
            tooltipText = "Level-order traversal (Breadth-first)";
            canExecute = !m_bst.isEmpty();
            break;
        case OperationMode::Initialize:
            buttonLabel = "Initialize Random";
            tooltipText = "Create BST with random values";
            break;
    }

    if (!canExecute) {
        ImGui::BeginDisabled();
    }

    if (ui::ButtonPrimary(buttonLabel.c_str(), ImVec2(220, 0))) {
        switch (m_currentMode) {
            case OperationMode::Insert:
                insertValue(m_inputValue);
                break;
            case OperationMode::Delete:
                deleteValue(m_inputValue);
                break;
            case OperationMode::Search:
                searchValue(m_inputValue);
                break;
            case OperationMode::TraverseInorder:
                traverseInorder();
                break;
            case OperationMode::TraversePreorder:
                traversePreorder();
                break;
            case OperationMode::TraversePostorder:
                traversePostorder();
                break;
            case OperationMode::TraverseLevelOrder:
                traverseLevelOrder();
                break;
            case OperationMode::Initialize:
                initializeRandom(m_initCount);
                break;
        }
    }

    if (!canExecute) {
        ImGui::EndDisabled();
    }

    ImGui::EndDisabled();
    ui::Tooltip(tooltipText.c_str());

    ImGui::Separator();

    // Playback controls
    ui::PlaybackControls(
        isPaused(),
        [this]() { play(); },
        [this]() { pause(); },
        [this]() { step(); },
        [this]() { reset(); }
    );

    ImGui::Spacing();
    if (ui::SpeedSlider(m_speed)) {
        setSpeed(m_speed);
    }

    ImGui::Separator();

    // Tree info
    ImGui::Text("Tree Info:");
    ImGui::Text("Nodes: %zu", m_bst.size());
    if (!m_bst.isEmpty()) {
        ImGui::Text("Height: %d", m_bst.height());
    }

    ImGui::End();
}

void BSTVisualizer::insertValue(int value) {
    if (!m_bst.insert(value)) {
        m_statusText = std::to_string(value) + " is already in the tree";
        return;
    }

    m_statusText = "Inserting " + std::to_string(value) + "...";
    m_view.moveTo(currentShape());
    m_view.light(value, colors::semantic::sorted, 0.3f);
    say("Inserted " + std::to_string(value));
}

void BSTVisualizer::deleteValue(int value) {
    if (!m_bst.remove(value)) {
        m_statusText = std::to_string(value) + " is not in the tree";
        return;
    }

    m_statusText = "Deleting " + std::to_string(value) + "...";
    m_view.remove(value, colors::semantic::error);
    m_view.moveTo(currentShape());
    say("Deleted " + std::to_string(value));
}

void BSTVisualizer::searchValue(int value) {
    m_statusText = "Searching for " + std::to_string(value) + "...";

    auto node = m_bst.root();
    while (node && node->data != value) {
        m_view.light(node->data, colors::semantic::comparing, 0.2f);
        node = value < node->data ? node->left : node->right;
    }
    if (node) {
        m_view.light(value, colors::semantic::sorted, 0.4f);
    }
    say(node ? "Found " + std::to_string(value) : std::to_string(value) + " is not in the tree");
}

void BSTVisualizer::traverseInorder() {
    visit("Inorder", collectTraversalOrder("inorder"));
}

void BSTVisualizer::traversePreorder() {
    visit("Preorder", collectTraversalOrder("preorder"));
}

void BSTVisualizer::traversePostorder() {
    visit("Postorder", collectTraversalOrder("postorder"));
}

void BSTVisualizer::traverseLevelOrder() {
    visit("Level order", m_bst.levelOrderTraversal());
}

void BSTVisualizer::visit(const std::string& name, const std::vector<int>& order) {
    m_statusText = name + ":";
    for (int value : order) {
        m_view.light(value, colors::semantic::highlight, 0.3f, [this, value]() {
            m_statusText += " " + std::to_string(value);
        });
    }
}

void BSTVisualizer::say(const std::string& status) {
    Animation done;
    done.duration = 0.01f;
    done.onComplete = [this, status]() { m_statusText = status; };
    m_animator.enqueue(done);
}

void BSTVisualizer::play() {
    m_animator.setPaused(false);
}

void BSTVisualizer::pause() {
    m_animator.setPaused(true);
}

void BSTVisualizer::step() {
    m_animator.finishCurrent();
}

void BSTVisualizer::reset() {
    m_animator.clear();
    m_bst.clear();
    for (int value : {50, 30, 70, 20, 40, 60, 80}) {
        m_bst.insert(value);
    }
    m_view.show(currentShape());
    m_canvas.resetView();
    m_statusText = "Seven values to start with";
}

void BSTVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string BSTVisualizer::getStatusText() const {
    return m_statusText;
}

bool BSTVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool BSTVisualizer::isPaused() const {
    return m_animator.isPaused();
}

TreeShape BSTVisualizer::currentShape() const {
    return shapeOf(m_bst.root(), [](const TreeNode<int>&) { return colors::semantic::elementBase; });
}

std::vector<int> BSTVisualizer::collectTraversalOrder(const std::string& type) {
    std::vector<int> result;

    if (type == "inorder") {
        m_bst.inorderTraversal([&result](const int& val) {
            result.push_back(val);
        });
    } else if (type == "preorder") {
        m_bst.preorderTraversal([&result](const int& val) {
            result.push_back(val);
        });
    } else if (type == "postorder") {
        m_bst.postorderTraversal([&result](const int& val) {
            result.push_back(val);
        });
    }

    return result;
}

void BSTVisualizer::initializeRandom(size_t count) {
    m_animator.clear();
    m_bst.clear();

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);
    while (m_bst.size() < count) {
        m_bst.insert(dis(gen));
    }

    m_view.show(currentShape());
    m_canvas.resetView();
    m_statusText = std::to_string(count) + " random values";
}

} // namespace dsav
