/**
 * @file linked_list_visualizer.cpp
 * @brief Implementation of Linked List visualizer
 */

#include "visualizers/linked_list_visualizer.hpp"
#include "ui_components.hpp"
#include <sstream>
#include <random>

namespace dsav {

static constexpr float HEAD_SPACE = 90.0f;      // room before the first node for the head pointer

LinkedListVisualizer::LinkedListVisualizer() {
    reset();
}

void LinkedListVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void LinkedListVisualizer::renderVisualization() {
    const glm::vec2 box(NODE_WIDTH, NODE_HEIGHT);
    const glm::vec2 halfway(0.0f, NODE_HEIGHT / 2.0f);     // where the arrows run
    m_canvas.begin(calculatePosition(0) - glm::vec2(HEAD_SPACE, 0.0f),
                   calculatePosition(m_list.size()) + box);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    auto arrow = [&](const glm::vec2& from, const glm::vec2& to, const glm::vec4& color) {
        renderArrow(drawList, m_canvas.toScreen(from), m_canvas.toScreen(to), color, 2.0f, 10.0f * m_canvas.scale());
    };

    const glm::vec2 first = calculatePosition(0) + halfway;
    m_canvas.write(first - glm::vec2(HEAD_SPACE - 20.0f, 0.0f), "head", colors::mocha::green);
    arrow(first - glm::vec2(HEAD_SPACE - 45.0f, 0.0f), first, colors::mocha::green);

    for (const auto& node : m_visualNodes) {
        VisualElement elem;
        elem.position = node.position;
        elem.size = box;
        elem.color = node.color;
        elem.borderColor = node.borderColor;
        elem.label = node.label;
        m_canvas.draw(elem);

        if (node.hasNext) {
            const glm::vec2 end = node.position + glm::vec2(NODE_WIDTH, 0.0f) + halfway;
            arrow(end, end + glm::vec2(NODE_SPACING, 0.0f), colors::mocha::blue);
        }
    }

    m_canvas.help();
}

void LinkedListVisualizer::renderControls() {
    ImGui::Begin("Linked list###Controls");

    // Status
    ui::StatusText(m_statusText.c_str(), "info");
    ImGui::Separator();

    // Operation mode selection
    ImGui::Text("Operation Mode:");
    const char* modes[] = {
        "Insert Front",
        "Insert Back",
        "Insert At",
        "Delete Front",
        "Delete Back",
        "Delete At",
        "Search"
    };
    int currentModeIdx = static_cast<int>(m_currentMode);
    if (ImGui::Combo("##Mode", &currentModeIdx, modes, IM_ARRAYSIZE(modes))) {
        m_currentMode = static_cast<OperationMode>(currentModeIdx);
    }

    ImGui::Separator();

    // Input fields
    ImGui::Text("Parameters:");
    ImGui::PushItemWidth(150.0f);

    // Value input (for Insert and Search)
    if (m_currentMode == OperationMode::InsertFront ||
        m_currentMode == OperationMode::InsertBack ||
        m_currentMode == OperationMode::InsertAt ||
        m_currentMode == OperationMode::Search) {
        ImGui::InputInt("Value", &m_inputValue);
    }

    // Index input (for InsertAt and DeleteAt)
    if (m_currentMode == OperationMode::InsertAt ||
        m_currentMode == OperationMode::DeleteAt) {
        ImGui::InputInt("Index", &m_inputIndex);
        if (m_inputIndex < 0) m_inputIndex = 0;
    }

    ImGui::PopItemWidth();

    ImGui::Spacing();

    // Execute button
    ImGui::BeginDisabled(isAnimating());

    bool canExecute = true;
    std::string buttonLabel = "Execute";
    std::string tooltipText = "";

    switch (m_currentMode) {
        case OperationMode::InsertFront:
            buttonLabel = "Insert Front";
            tooltipText = "Insert node at the beginning of the list";
            break;
        case OperationMode::InsertBack:
            buttonLabel = "Insert Back";
            tooltipText = "Insert node at the end of the list";
            break;
        case OperationMode::InsertAt:
            buttonLabel = "Insert At";
            tooltipText = "Insert node at specific index";
            canExecute = static_cast<size_t>(m_inputIndex) <= m_list.size();
            break;
        case OperationMode::DeleteFront:
            buttonLabel = "Delete Front";
            tooltipText = "Delete first node";
            canExecute = !m_list.isEmpty();
            break;
        case OperationMode::DeleteBack:
            buttonLabel = "Delete Back";
            tooltipText = "Delete last node";
            canExecute = !m_list.isEmpty();
            break;
        case OperationMode::DeleteAt:
            buttonLabel = "Delete At";
            tooltipText = "Delete node at specific index";
            canExecute = !m_list.isEmpty() && static_cast<size_t>(m_inputIndex) < m_list.size();
            break;
        case OperationMode::Search:
            buttonLabel = "Search";
            tooltipText = "Search for value in list";
            canExecute = !m_list.isEmpty();
            break;
    }

    if (!canExecute) {
        ImGui::BeginDisabled();
    }

    if (ui::ButtonPrimary(buttonLabel.c_str(), ImVec2(200, 0))) {
        switch (m_currentMode) {
            case OperationMode::InsertFront:
                insertFrontValue(m_inputValue);
                break;
            case OperationMode::InsertBack:
                insertBackValue(m_inputValue);
                break;
            case OperationMode::InsertAt:
                insertAtValue(static_cast<size_t>(m_inputIndex), m_inputValue);
                break;
            case OperationMode::DeleteFront:
                deleteFrontValue();
                break;
            case OperationMode::DeleteBack:
                deleteBackValue();
                break;
            case OperationMode::DeleteAt:
                deleteAtValue(static_cast<size_t>(m_inputIndex));
                break;
            case OperationMode::Search:
                searchValue(m_inputValue);
                break;
        }
    }

    if (!canExecute) {
        ImGui::EndDisabled();
    }

    ImGui::EndDisabled();
    ui::Tooltip(tooltipText.c_str());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Initialize operation
    ImGui::Text("Initialize:");
    ImGui::PushItemWidth(150.0f);
    ImGui::InputInt("Count", &m_initCount);
    if (m_initCount < 1) m_initCount = 1;
    if (m_initCount > 20) m_initCount = 20;  // Reasonable limit
    ImGui::PopItemWidth();

    ImGui::BeginDisabled(isAnimating());
    if (ui::ButtonPrimary("Initialize Random", ImVec2(200, 0))) {
        initializeRandom(static_cast<size_t>(m_initCount));
    }
    ImGui::EndDisabled();
    ui::Tooltip("Fill list with random values (clears existing list)");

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

    // List info
    ImGui::Text("List Info:");
    ImGui::Text("Size: %zu nodes", m_list.size());

    ImGui::End();
}

void LinkedListVisualizer::insertFrontValue(int value) {
    // Update status
    std::ostringstream oss;
    oss << "Inserting " << value << " at front...";
    m_statusText = oss.str();

    // Insert into actual list
    m_list.insertFront(value);

    // Recreate visuals
    syncVisuals();

    // Animate: highlight new node (first one)
    if (!m_visualNodes.empty()) {
        auto& newNode = m_visualNodes.front();

        Animation flashGreen = createColorAnimation(
            newNode.color,
            colors::semantic::sorted,
            0.3f
        );
        m_animator.enqueue(flashGreen);

        Animation flashBack = createColorAnimation(
            newNode.color,
            colors::semantic::elementBase,
            0.3f
        );
        flashBack.onComplete = [this, value]() {
            std::ostringstream oss;
            oss << "Inserted " << value << " at front";
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashBack);
    }
}

void LinkedListVisualizer::insertBackValue(int value) {
    // Update status
    std::ostringstream oss;
    oss << "Inserting " << value << " at back...";
    m_statusText = oss.str();

    // Insert into actual list
    m_list.insertBack(value);

    // Recreate visuals
    syncVisuals();

    // Animate: highlight new node (last one)
    if (!m_visualNodes.empty()) {
        auto& newNode = m_visualNodes.back();

        Animation flashGreen = createColorAnimation(
            newNode.color,
            colors::semantic::sorted,
            0.3f
        );
        m_animator.enqueue(flashGreen);

        Animation flashBack = createColorAnimation(
            newNode.color,
            colors::semantic::elementBase,
            0.3f
        );
        flashBack.onComplete = [this, value]() {
            std::ostringstream oss;
            oss << "Inserted " << value << " at back";
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashBack);
    }
}

void LinkedListVisualizer::insertAtValue(size_t index, int value) {
    if (index > m_list.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    // Update status
    std::ostringstream oss;
    oss << "Inserting " << value << " at index " << index << "...";
    m_statusText = oss.str();

    // Insert into actual list
    m_list.insertAt(index, value);

    // Recreate visuals
    syncVisuals();

    // Animate: highlight new node
    if (index < m_visualNodes.size()) {
        auto& newNode = m_visualNodes[index];

        Animation flashGreen = createColorAnimation(
            newNode.color,
            colors::semantic::sorted,
            0.3f
        );
        m_animator.enqueue(flashGreen);

        Animation flashBack = createColorAnimation(
            newNode.color,
            colors::semantic::elementBase,
            0.3f
        );
        flashBack.onComplete = [this, value, index]() {
            std::ostringstream oss;
            oss << "Inserted " << value << " at index " << index;
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashBack);
    }
}

void LinkedListVisualizer::deleteFrontValue() {
    if (m_list.isEmpty()) {
        m_statusText = "Error: List is empty!";
        return;
    }

    // Get the value before deleting
    auto current = m_list.head();
    int value = current->data;

    // Update status
    std::ostringstream oss;
    oss << "Deleting front node...";
    m_statusText = oss.str();

    // Animate deletion
    if (!m_visualNodes.empty()) {
        auto& node = m_visualNodes.front();

        Animation flashRed = createColorAnimation(node.color, colors::semantic::error, 0.3f);
        flashRed.onComplete = [this, value]() {
            // Actually delete from list
            m_list.deleteFront();
            syncVisuals();

            std::ostringstream oss;
            oss << "Deleted " << value << " from front";
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashRed);
    }
}

void LinkedListVisualizer::deleteBackValue() {
    if (m_list.isEmpty()) {
        m_statusText = "Error: List is empty!";
        return;
    }

    // Get the last value
    int value = 0;
    auto current = m_list.head();
    while (current) {
        value = current->data;
        current = current->next;
    }

    // Update status
    std::ostringstream oss;
    oss << "Deleting back node...";
    m_statusText = oss.str();

    // Animate deletion
    if (!m_visualNodes.empty()) {
        auto& node = m_visualNodes.back();

        Animation flashRed = createColorAnimation(node.color, colors::semantic::error, 0.3f);
        flashRed.onComplete = [this, value]() {
            // Actually delete from list
            m_list.deleteBack();
            syncVisuals();

            std::ostringstream oss;
            oss << "Deleted " << value << " from back";
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashRed);
    }
}

void LinkedListVisualizer::deleteAtValue(size_t index) {
    if (index >= m_list.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    // Get the value at index
    int value = 0;
    auto current = m_list.head();
    for (size_t i = 0; i < index; ++i) {
        current = current->next;
    }
    value = current->data;

    // Update status
    std::ostringstream oss;
    oss << "Deleting node at index " << index << "...";
    m_statusText = oss.str();

    // Animate deletion
    if (index < m_visualNodes.size()) {
        auto& node = m_visualNodes[index];

        Animation flashRed = createColorAnimation(node.color, colors::semantic::error, 0.3f);
        flashRed.onComplete = [this, value, index]() {
            // Actually delete from list
            m_list.deleteAt(index);
            syncVisuals();

            std::ostringstream oss;
            oss << "Deleted " << value << " from index " << index;
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashRed);
    }
}

void LinkedListVisualizer::searchValue(int value) {
    if (m_list.isEmpty()) {
        m_statusText = "Error: List is empty!";
        return;
    }

    // Update status
    std::ostringstream oss;
    oss << "Searching for " << value << "...";
    m_statusText = oss.str();

    // Animate: highlight each node being checked
    bool found = false;
    auto current = m_list.head();
    size_t index = 0;

    while (current) {
        if (index < m_visualNodes.size()) {
            auto& node = m_visualNodes[index];

            if (current->data == value && !found) {
                // Found! Highlight in green
                Animation highlightFound = createColorAnimation(
                    node.color,
                    colors::semantic::sorted,
                    0.3f
                );
                highlightFound.onComplete = [this, value, index]() {
                    std::ostringstream oss;
                    oss << "Found " << value << " at index " << index;
                    m_statusText = oss.str();
                };
                m_animator.enqueue(highlightFound);

                Animation restore = createColorAnimation(
                    node.color,
                    colors::semantic::elementBase,
                    0.3f
                );
                m_animator.enqueue(restore);
                found = true;
                break;
            } else {
                // Checking this node
                Animation checking = createColorAnimation(
                    node.color,
                    colors::semantic::comparing,
                    0.2f
                );
                m_animator.enqueue(checking);

                Animation restore = createColorAnimation(
                    node.color,
                    colors::semantic::elementBase,
                    0.2f
                );

                // If this is the last node and not found, update status
                if (!current->next && !found) {
                    restore.onComplete = [this, value]() {
                        std::ostringstream oss;
                        oss << "Value " << value << " not found in list";
                        m_statusText = oss.str();
                    };
                }

                m_animator.enqueue(restore);
            }
        }

        current = current->next;
        index++;
    }
}

void LinkedListVisualizer::initializeRandom(size_t count) {
    // Clear existing list
    m_list.clear();
    m_visualNodes.clear();
    m_animator.clear();

    // Update status
    std::ostringstream oss;
    oss << "Initializing list with " << count << " random nodes...";
    m_statusText = oss.str();

    // Generate random values
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);

    // Populate list with random values
    for (size_t i = 0; i < count; ++i) {
        m_list.insertBack(dis(gen));
    }

    // Sync visuals (includes NULL node)
    syncVisuals();

    // Animate each node appearing with a cascade effect
    for (size_t i = 0; i < m_visualNodes.size(); ++i) {
        // Skip the NULL node for animation
        if (m_visualNodes[i].isNull) continue;

        auto& node = m_visualNodes[i];

        // Flash to show appearance
        node.color = colors::semantic::highlight;
        Animation fadeIn = createColorAnimation(node.color, colors::semantic::elementBase, 0.1f);
        if (i == m_visualNodes.size() - 2) {  // -2 because last is NULL node
            fadeIn.onComplete = [this, count]() {
                std::ostringstream oss;
                oss << "Initialized list with " << count << " random nodes";
                m_statusText = oss.str();
            };
        }
        m_animator.enqueue(fadeIn);
    }

    m_canvas.resetView();
}

void LinkedListVisualizer::play() {
    m_animator.setPaused(false);
}

void LinkedListVisualizer::pause() {
    m_animator.setPaused(true);
}

void LinkedListVisualizer::step() {
    m_animator.finishCurrent();
}

void LinkedListVisualizer::reset() {
    m_animator.clear();
    m_list.clear();
    for (int value : {10, 20, 30}) {
        m_list.insertBack(value);
    }
    syncVisuals();
    m_canvas.resetView();
    m_statusText = "Three nodes to start with";
}

void LinkedListVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string LinkedListVisualizer::getStatusText() const {
    return m_statusText;
}

bool LinkedListVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool LinkedListVisualizer::isPaused() const {
    return m_animator.isPaused();
}

void LinkedListVisualizer::syncVisuals() {
    m_visualNodes.clear();

    auto current = m_list.head();
    size_t index = 0;

    // Add regular data nodes
    while (current) {
        VisualNode vnode;
        vnode.position = calculatePosition(index);
        vnode.size = glm::vec2(NODE_WIDTH, NODE_HEIGHT);
        vnode.color = colors::semantic::elementBase;
        vnode.borderColor = colors::semantic::elementBorder;
        vnode.label = std::to_string(current->data);
        vnode.hasNext = true;  // Always has next (points to next node or NULL node)
        vnode.isNull = false;

        m_visualNodes.push_back(vnode);

        current = current->next;
        index++;
    }

    // Always add NULL terminator node at the end
    VisualNode nullNode;
    nullNode.position = calculatePosition(index);
    nullNode.size = glm::vec2(NODE_WIDTH, NODE_HEIGHT);
    nullNode.color = colors::withAlpha(colors::mocha::surface1, 0.5f);
    nullNode.borderColor = colors::mocha::overlay0;
    nullNode.label = "NULL";
    nullNode.hasNext = false;
    nullNode.isNull = true;

    m_visualNodes.push_back(nullNode);
}

glm::vec2 LinkedListVisualizer::calculatePosition(size_t index) const {
    return glm::vec2(index * (NODE_WIDTH + NODE_SPACING), 0.0f);
}

} // namespace dsav
