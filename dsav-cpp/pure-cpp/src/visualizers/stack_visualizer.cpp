/**
 * @file stack_visualizer.cpp
 * @brief Implementation of Stack visualizer
 */

#include "visualizers/stack_visualizer.hpp"
#include "ui_components.hpp"
#include <sstream>
#include <random>

namespace dsav {

static constexpr float LABEL_SPACE = 70.0f;     // room beside the column for its labels
static constexpr float ABOVE = -200.0f;         // where a value comes from and goes to

StackVisualizer::StackVisualizer(size_t maxSize) {
    (void)maxSize;  // Unused for now, stack has fixed size
    reset();
}

void StackVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void StackVisualizer::renderVisualization() {
    const glm::vec2 box(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    m_canvas.begin(calculatePosition(m_stack.capacity() - 1) - glm::vec2(LABEL_SPACE, 0.0f),
                   calculatePosition(0) + box + glm::vec2(LABEL_SPACE, 0.0f));

    // Every slot there is, then the ones in use
    for (size_t i = 0; i < m_stack.capacity(); ++i) {
        m_canvas.draw(emptySlot(calculatePosition(i), box));
        m_canvas.write(calculatePosition(i) + glm::vec2(-25.0f, ELEMENT_HEIGHT / 2.0f),
                       std::to_string(i).c_str(), colors::mocha::overlay2);
    }
    for (const auto& elem : m_elements) {
        m_canvas.draw(elem);
    }

    if (!m_stack.isEmpty()) {
        m_canvas.write(calculatePosition(m_stack.size() - 1) + glm::vec2(ELEMENT_WIDTH + 35.0f, ELEMENT_HEIGHT / 2.0f),
                       "< top", colors::mocha::blue);
    }

    m_canvas.help();
}

void StackVisualizer::renderControls() {
    ImGui::Begin("Stack###Controls");

    // Status
    ui::StatusText(m_statusText.c_str(), "info");
    ImGui::Separator();

    // Input and operations
    ImGui::Text("Operations:");
    ImGui::PushItemWidth(150.0f);
    ImGui::InputInt("Value", &m_inputValue);
    ImGui::PopItemWidth();

    ImGui::BeginDisabled(m_stack.isFull() || isAnimating());
    if (ui::ButtonSuccess("Push", ImVec2(100, 0))) {
        pushValue(m_inputValue);
    }
    ImGui::EndDisabled();
    ui::Tooltip("Add element to top of stack");

    ImGui::SameLine();

    ImGui::BeginDisabled(m_stack.isEmpty() || isAnimating());
    if (ui::ButtonDanger("Pop", ImVec2(100, 0))) {
        popValue();
    }
    ImGui::EndDisabled();
    ui::Tooltip("Remove element from top of stack");

    ImGui::BeginDisabled(m_stack.isEmpty() || isAnimating());
    if (ImGui::Button("Peek", ImVec2(100, 0))) {
        peekValue();
    }
    ImGui::EndDisabled();
    ui::Tooltip("View top element without removing");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Initialize operation
    ImGui::Text("Initialize:");
    ImGui::PushItemWidth(150.0f);
    ImGui::InputInt("Count", &m_initCount);
    if (m_initCount < 1) m_initCount = 1;
    if (m_initCount > static_cast<int>(m_stack.capacity())) {
        m_initCount = static_cast<int>(m_stack.capacity());
    }
    ImGui::PopItemWidth();

    ImGui::BeginDisabled(isAnimating());
    if (ui::ButtonPrimary("Initialize Random", ImVec2(200, 0))) {
        initializeRandom(static_cast<size_t>(m_initCount));
    }
    ImGui::EndDisabled();
    ui::Tooltip("Fill stack with random values (clears existing stack)");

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

    // Stack info
    ImGui::Text("Stack Info:");
    ImGui::Text("Size: %zu / %zu", m_stack.size(), m_stack.capacity());
    ImGui::ProgressBar(
        static_cast<float>(m_stack.size()) / static_cast<float>(m_stack.capacity()),
        ImVec2(-1, 0)
    );

    ImGui::End();
}

void StackVisualizer::pushValue(int value) {
    // Check if stack is full
    if (m_stack.isFull()) {
        m_statusText = "Error: Stack Overflow!";
        return;
    }

    // Push to actual stack
    m_stack.push(value);

    // Update status
    std::ostringstream oss;
    oss << "Pushing " << value << "...";
    m_statusText = oss.str();

    // Create visual element for the new value
    size_t newIndex = m_stack.size() - 1;
    glm::vec2 targetPos = calculatePosition(newIndex);

    VisualElement newElem;
    newElem.position = glm::vec2(targetPos.x, ABOVE);
    newElem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    newElem.color = colors::semantic::elementBase;
    newElem.borderColor = colors::semantic::active;
    newElem.label = std::to_string(value);

    if (!m_elements.empty()) {
        m_elements.back().borderColor = colors::semantic::elementBorder;
    }
    m_elements.push_back(newElem);

    // Animate: Drop down from top
    auto& elem = m_elements.back();
    Animation dropAnim = createMoveAnimation(elem.position, targetPos, 0.4f);
    dropAnim.easingFn = easing::easeOutBounce;
    m_animator.enqueue(dropAnim);

    // Flash color to indicate success
    Animation flashGreen = createColorAnimation(elem.color, colors::semantic::sorted, 0.2f);
    m_animator.enqueue(flashGreen);

    Animation flashBack = createColorAnimation(elem.color, colors::semantic::elementBase, 0.2f);
    flashBack.onComplete = [this, value]() {
        std::ostringstream oss;
        oss << "Pushed " << value << " successfully";
        m_statusText = oss.str();
    };
    m_animator.enqueue(flashBack);
}

void StackVisualizer::popValue() {
    // Check if stack is empty
    if (m_stack.isEmpty()) {
        m_statusText = "Error: Stack Underflow!";
        return;
    }

    // Get the value before popping
    auto value = m_stack.peek();
    if (!value) return;

    // Update status
    std::ostringstream oss;
    oss << "Popping " << *value << "...";
    m_statusText = oss.str();

    // Animate: Flash red, then slide up and fade out
    auto& elem = m_elements.back();

    Animation flashRed = createColorAnimation(elem.color, colors::semantic::error, 0.2f);
    m_animator.enqueue(flashRed);

    Animation slideUp = createMoveAnimation(
        elem.position,
        glm::vec2(elem.position.x, ABOVE),
        0.4f
    );
    slideUp.easingFn = easing::easeIn;
    slideUp.onComplete = [this, value]() {
        m_elements.pop_back();
        if (!m_elements.empty()) {
            m_elements.back().borderColor = colors::semantic::active;
        }

        std::ostringstream oss;
        oss << "Popped " << *value << " successfully";
        m_statusText = oss.str();
    };
    m_animator.enqueue(slideUp);

    // Pop from actual stack
    m_stack.pop();
}

void StackVisualizer::peekValue() {
    auto value = m_stack.peek();
    if (value) {
        std::ostringstream oss;
        oss << "Top element: " << *value;
        m_statusText = oss.str();

        // Highlight the top element briefly
        if (!m_elements.empty()) {
            auto& elem = m_elements.back();
            glm::vec4 originalColor = elem.color;

            Animation highlight = createColorAnimation(elem.color, colors::semantic::highlight, 0.3f);
            m_animator.enqueue(highlight);

            Animation restore = createColorAnimation(elem.color, originalColor, 0.3f);
            m_animator.enqueue(restore);
        }
    }
}

void StackVisualizer::initializeRandom(size_t count) {
    // Clear existing stack
    m_stack.clear();
    m_elements.clear();
    m_animator.clear();

    // Clamp count to capacity
    if (count > m_stack.capacity()) {
        count = m_stack.capacity();
    }

    // Update status
    std::ostringstream oss;
    oss << "Initializing stack with " << count << " random elements...";
    m_statusText = oss.str();

    // Generate random values
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);

    // Populate stack with random values
    for (size_t i = 0; i < count; ++i) {
        m_stack.push(dis(gen));
    }

    // Sync visuals
    syncVisuals();

    // Animate each element appearing with a cascade effect from bottom to top
    for (size_t i = 0; i < m_elements.size(); ++i) {
        auto& elem = m_elements[i];

        elem.color = colors::semantic::highlight;
        Animation fadeIn = createColorAnimation(elem.color, colors::semantic::elementBase, 0.1f);
        if (i == m_elements.size() - 1) {
            fadeIn.onComplete = [this, count]() {
                std::ostringstream oss;
                oss << "Initialized stack with " << count << " random elements";
                m_statusText = oss.str();
            };
        }
        m_animator.enqueue(fadeIn);
    }

    m_canvas.resetView();
}

void StackVisualizer::play() {
    m_animator.setPaused(false);
}

void StackVisualizer::pause() {
    m_animator.setPaused(true);
}

void StackVisualizer::step() {
    m_animator.finishCurrent();
}

void StackVisualizer::reset() {
    m_animator.clear();
    m_stack.clear();
    for (int value : {10, 20, 30}) {
        m_stack.push(value);
    }
    syncVisuals();
    m_canvas.resetView();
    m_statusText = "Three values to start with, 30 on top";
}

void StackVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string StackVisualizer::getStatusText() const {
    return m_statusText;
}

bool StackVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool StackVisualizer::isPaused() const {
    return m_animator.isPaused();
}

void StackVisualizer::syncVisuals() {
    m_elements.clear();

    for (size_t i = 0; i < m_stack.size(); ++i) {
        VisualElement elem;
        elem.position = calculatePosition(i);
        elem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
        elem.color = colors::semantic::elementBase;
        elem.borderColor = (i == m_stack.size() - 1)
            ? colors::semantic::active
            : colors::semantic::elementBorder;
        elem.label = std::to_string(m_stack.at(i));

        m_elements.push_back(elem);
    }
}

glm::vec2 StackVisualizer::calculatePosition(size_t index) const {
    size_t fromTop = m_stack.capacity() - 1 - index;
    return glm::vec2(0.0f, fromTop * (ELEMENT_HEIGHT + ELEMENT_SPACING));
}

} // namespace dsav
