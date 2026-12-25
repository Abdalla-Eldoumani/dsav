/**
 * @file asm_stack_visualizer.cpp
 * @brief Implementation of stack visualizer with assembly backend
 */

#include "asm_stack_visualizer.hpp"
#include <sstream>

namespace dsav {

static constexpr float LABEL_SPACE = 70.0f;     // room beside the column for its labels

AsmStackVisualizer::AsmStackVisualizer() {
    stack_clear();
    for (int value : {10, 20, 30}) {
        stack_push(value);
    }
    syncFromAssembly();
    m_statusText = "Three values, pushed by the assembly";
}

void AsmStackVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void AsmStackVisualizer::renderVisualization() {
    const glm::vec2 box(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    const int capacity = stack_get_capacity();
    const int top = stack_get_top();
    m_canvas.begin(calculatePosition(capacity - 1) - glm::vec2(LABEL_SPACE, 0.0f),
                   calculatePosition(0) + box + glm::vec2(LABEL_SPACE, 0.0f));

    // Every slot there is, then the ones in use
    for (int i = 0; i < capacity; ++i) {
        m_canvas.draw(emptySlot(calculatePosition(i), box));
        m_canvas.write(calculatePosition(i) + glm::vec2(-25.0f, ELEMENT_HEIGHT / 2.0f),
                       std::to_string(i).c_str(), colors::mocha::overlay2);
    }
    for (const auto& elem : m_elements) {
        m_canvas.draw(elem);
    }
    if (top >= 0) {
        m_canvas.write(calculatePosition(top) + glm::vec2(ELEMENT_WIDTH + 35.0f, ELEMENT_HEIGHT / 2.0f),
                       "< top", colors::mocha::blue);
    }

    m_canvas.help();
}

void AsmStackVisualizer::renderControls() {
    ImGui::Text("Stack Operations");
    ImGui::Separator();

    // Input for push value
    ImGui::SetNextItemWidth(150.0f);
    ImGui::InputInt("Value", &m_inputValue);

    // Push button
    if (ImGui::Button("Push", ImVec2(150, 0))) {
        pushValue(m_inputValue);
    }

    ImGui::SameLine();

    // Pop button
    if (ImGui::Button("Pop", ImVec2(150, 0))) {
        popValue();
    }

    // Peek button
    if (ImGui::Button("Peek", ImVec2(150, 0))) {
        peekValue();
    }

    ImGui::SameLine();

    // Clear button
    if (ImGui::Button("Clear", ImVec2(150, 0))) {
        reset();
    }

    ImGui::Separator();

    // Status text
    ImGui::TextWrapped("%s", m_statusText.c_str());
}

void AsmStackVisualizer::play() {
    m_animator.setPaused(false);
}

void AsmStackVisualizer::pause() {
    m_animator.setPaused(true);
}

void AsmStackVisualizer::step() {
    m_animator.finishCurrent();
}

void AsmStackVisualizer::reset() {
    // Clear assembly stack
    stack_clear();

    // Clear animations
    m_animator.clear();

    // Sync visuals
    syncFromAssembly();

    m_statusText = "Stack cleared";
}

void AsmStackVisualizer::setSpeed(float speed) {
    m_animator.setSpeedMultiplier(speed);
}

std::string AsmStackVisualizer::getStatusText() const {
    return m_statusText;
}

bool AsmStackVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool AsmStackVisualizer::isPaused() const {
    return m_animator.isPaused();
}

void AsmStackVisualizer::pushValue(int value) {
    // Call assembly function
    int success = stack_push(value);

    if (success) {
        // Animation: Element appears and drops into place
        size_t oldSize = m_elements.size();

        // Sync from assembly to get new state
        syncFromAssembly();

        if (m_elements.size() > oldSize) {
            // Animate the new element dropping in
            auto& newElement = m_elements.back();
            float targetY = newElement.position.y;
            newElement.position.y = -200.0f;  // Start above view

            // Create drop animation
            m_animator.enqueue(createMoveAnimation(
                newElement.position,
                glm::vec2(newElement.position.x, targetY),
                0.3f
            ));

            // Flash green to indicate success
            m_animator.enqueue(createColorAnimation(
                newElement.color,
                colors::semantic::sorted,
                0.2f
            ));
            m_animator.enqueue(createColorAnimation(
                newElement.color,
                colors::semantic::elementBase,
                0.2f
            ));
        }

        std::ostringstream oss;
        oss << "Pushed " << value;
        m_statusText = oss.str();
    } else {
        m_statusText = "Stack Overflow! Cannot push.";
    }
}

void AsmStackVisualizer::popValue() {
    if (stack_is_empty()) {
        m_statusText = "Stack Underflow! Cannot pop.";
        return;
    }

    int value = stack_pop();
    syncFromAssembly();
    m_statusText = "Popped " + std::to_string(value);
}

void AsmStackVisualizer::peekValue() {
    if (stack_is_empty()) {
        m_statusText = "Stack is empty! Cannot peek.";
        return;
    }

    auto& topElement = m_elements.back();
    m_animator.enqueue(createColorAnimation(topElement.color, colors::semantic::highlight, 0.3f));
    m_animator.enqueue(createColorAnimation(topElement.color, colors::semantic::elementBase, 0.3f));
    m_statusText = "Peeked: " + std::to_string(stack_peek());
}

void AsmStackVisualizer::syncFromAssembly() {
    // Read current state from assembly
    int* data = stack_get_data();
    int top = stack_get_top();
    int capacity = stack_get_capacity();

    // Clear existing visual elements
    m_animator.clear();     // its animations point into the elements
    m_elements.clear();

    // Create visual elements for each stack item
    for (int i = 0; i <= top && i < capacity; ++i) {
        VisualElement elem;
        elem.label = std::to_string(data[i]);
        elem.position = calculatePosition(i);
        elem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
        elem.color = colors::semantic::elementBase;
        elem.borderColor = (i == top) ? colors::semantic::active : colors::semantic::elementBorder;
        m_elements.push_back(elem);
    }
}

glm::vec2 AsmStackVisualizer::calculatePosition(size_t index) const {
    int fromTop = stack_get_capacity() - 1 - static_cast<int>(index);
    return glm::vec2(0.0f, fromTop * (ELEMENT_HEIGHT + ELEMENT_SPACING));
}

} // namespace dsav
