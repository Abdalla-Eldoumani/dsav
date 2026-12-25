/**
 * @file rbtree_visualizer.cpp
 * @brief Implementation of RB tree visualizer
 */

#include "visualizers/rbtree_visualizer.hpp"
#include "ui_components.hpp"
#include <random>
#include <algorithm>

namespace dsav {

RBTreeVisualizer::RBTreeVisualizer() {
    m_rbTree.onRepair = [this](const std::string& reason) {
        m_repairs.push_back({reason, currentShape()});
    };
    reset();
}

void RBTreeVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void RBTreeVisualizer::renderVisualization() {
    m_view.render(m_canvas, m_showNIL);
}

void RBTreeVisualizer::renderControls() {
    ImGui::Begin("Red-black tree###Controls");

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

    // Value input (for Insert, Search)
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
            tooltipText = "Insert value into RB tree";
            break;
        case OperationMode::Delete:
            buttonLabel = "Delete";
            tooltipText = "Delete value from RB tree";
            canExecute = !m_rbTree.isEmpty();
            break;
        case OperationMode::Search:
            buttonLabel = "Search";
            tooltipText = "Search for value in RB tree";
            canExecute = !m_rbTree.isEmpty();
            break;
        case OperationMode::TraverseInorder:
            buttonLabel = "Traverse Inorder";
            tooltipText = "Inorder traversal (Left-Root-Right)";
            canExecute = !m_rbTree.isEmpty();
            break;
        case OperationMode::Initialize:
            buttonLabel = "Initialize Random";
            tooltipText = "Create RB tree with random values";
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

    // Display options
    ImGui::Text("Display Options:");
    ImGui::Checkbox("Show NIL Leaves", &m_showNIL);
    ui::Tooltip("Every path ends in one, and they count as black");

    ImGui::Checkbox("Explain Repairs", &m_showCaseExplanation);
    ui::Tooltip("Say why the tree recolours and rotates");

    ImGui::Separator();

    // Tree info
    ImGui::Text("Tree Info:");
    ImGui::Text("Nodes: %zu", m_rbTree.size());
    if (!m_rbTree.isEmpty()) {
        ImGui::Text("Height: %d", m_rbTree.height());
        ImGui::Text("Black nodes on every path: %d", m_rbTree.blackHeight());

        // The tree is ahead of the drawing until the repairs have played
        if (isAnimating()) {
            ImGui::TextColored(colors::toImGui(colors::semantic::comparing), "Checking the rules...");
        } else {
            bool isValid = m_rbTree.verifyProperties();
            ImGui::TextColored(
                isValid ? colors::toImGui(colors::semantic::sorted) : colors::toImGui(colors::semantic::error),
                "%s", isValid ? "All five rules hold" : "A rule is broken"
            );
        }
    }

    if (m_showCaseExplanation && m_told > 0) {
        ImGui::Separator();
        ImGui::Text("Repairs:");
        for (size_t i = 0; i < m_told; ++i) {
            ImGui::TextWrapped("%zu. %s", i + 1, m_repairs[i].reason.c_str());
        }
    }

    ImGui::End();
}

void RBTreeVisualizer::insertValue(int value) {
    if (m_rbTree.search(value)) {
        m_statusText = std::to_string(value) + " is already in the tree";
        return;
    }

    m_statusText = "Inserting " + std::to_string(value) + "...";
    playChange([this, value]() { m_rbTree.insert(value); });
    m_view.light(value, colors::semantic::sorted, 0.3f);
    say("Inserted " + std::to_string(value));
}

void RBTreeVisualizer::deleteValue(int value) {
    if (!m_rbTree.search(value)) {
        m_statusText = std::to_string(value) + " is not in the tree";
        return;
    }

    m_statusText = "Deleting " + std::to_string(value) + "...";
    m_view.remove(value, colors::semantic::swapping);
    playChange([this, value]() { m_rbTree.remove(value); });
    say("Deleted " + std::to_string(value));
}

void RBTreeVisualizer::playChange(const std::function<void()>& change) {
    m_repairs.clear();
    m_told = 0;
    change();

    for (size_t i = 0; i < m_repairs.size(); ++i) {
        m_view.moveTo(m_repairs[i].before);

        Animation read;     // time to read the reason before the nodes move
        read.duration = 1.5f;
        read.updateFn = [this, i](float) { m_told = i + 1; };
        m_animator.enqueue(read);
    }
    m_view.moveTo(currentShape());
}

void RBTreeVisualizer::searchValue(int value) {
    m_statusText = "Searching for " + std::to_string(value) + "...";

    auto node = m_rbTree.root();
    while (node && node->data != value) {
        m_view.light(node->data, colors::semantic::comparing, 0.2f);
        node = value < node->data ? node->left : node->right;
    }
    if (node) {
        m_view.light(value, colors::semantic::sorted, 0.4f);
    }
    say(node ? "Found " + std::to_string(value) : std::to_string(value) + " is not in the tree");
}

void RBTreeVisualizer::traverseInorder() {
    m_statusText = "Inorder:";
    m_rbTree.inorderTraversal([this](const int& value) {
        m_view.light(value, colors::semantic::highlight, 0.3f, [this, value]() {
            m_statusText += " " + std::to_string(value);
        });
    });
}

void RBTreeVisualizer::initializeRandom(size_t count) {
    m_rbTree.clear();

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);
    while (m_rbTree.size() < count) {
        m_rbTree.insert(dis(gen));
    }
    showAtOnce(std::to_string(count) + " random values");
}

void RBTreeVisualizer::showAtOnce(const std::string& status) {
    m_animator.clear();
    m_repairs.clear();
    m_told = 0;
    m_view.show(currentShape());
    m_canvas.resetView();
    m_statusText = status;
}

void RBTreeVisualizer::say(const std::string& status) {
    Animation done;
    done.duration = 0.01f;
    done.onComplete = [this, status]() { m_statusText = status; };
    m_animator.enqueue(done);
}

void RBTreeVisualizer::play() {
    m_animator.setPaused(false);
}

void RBTreeVisualizer::pause() {
    m_animator.setPaused(true);
}

void RBTreeVisualizer::step() {
    m_animator.finishCurrent();
}

void RBTreeVisualizer::reset() {
    m_rbTree.clear();
    for (int value : {50, 30, 70, 20, 40, 60, 80}) {
        m_rbTree.insert(value);
    }
    showAtOnce("Seven values to start with");
}

void RBTreeVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string RBTreeVisualizer::getStatusText() const {
    return m_statusText;
}

bool RBTreeVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool RBTreeVisualizer::isPaused() const {
    return m_animator.isPaused();
}

TreeShape RBTreeVisualizer::currentShape() const {
    return shapeOf(m_rbTree.root(), [](const RBTreeNode<int>& node) {
        return node.color == RBColor::RED ? colors::mocha::red : colors::mocha::crust;
    });
}

} // namespace dsav
