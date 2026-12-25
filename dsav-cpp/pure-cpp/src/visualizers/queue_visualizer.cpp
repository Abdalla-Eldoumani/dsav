/**
 * @file queue_visualizer.cpp
 * @brief Implementation of Queue visualizer
 */

#include "visualizers/queue_visualizer.hpp"
#include "ui_components.hpp"
#include <sstream>
#include <random>

namespace dsav {

static constexpr float LABEL_SPACE = 50.0f;     // room above and below the slots for their labels

QueueVisualizer::QueueVisualizer(size_t maxSize) {
    (void)maxSize;  // Unused for now, queue has fixed size
    reset();
}

void QueueVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void QueueVisualizer::renderVisualization() {
    const glm::vec2 box(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    m_canvas.begin(calculatePosition(0) - glm::vec2(0.0f, LABEL_SPACE),
                   calculatePosition(m_queue.capacity() - 1) + box + glm::vec2(0.0f, LABEL_SPACE));

    // Every slot of the buffer, then the ones in use
    for (size_t i = 0; i < m_queue.capacity(); ++i) {
        VisualElement slot = emptySlot(calculatePosition(i), box);
        slot.sublabel = std::to_string(i);
        m_canvas.draw(slot);
    }
    for (const auto& elem : m_elements) {
        m_canvas.draw(elem);
    }

    const glm::vec2 middle(ELEMENT_WIDTH / 2.0f, ELEMENT_HEIGHT / 2.0f);
    if (!m_queue.isEmpty()) {
        m_canvas.write(calculatePosition(m_queue.frontIndex()) + middle - glm::vec2(0.0f, 55.0f),
                       "front", colors::mocha::green);
    }
    if (!m_queue.isFull()) {
        m_canvas.write(calculatePosition(m_queue.rearIndex()) + middle + glm::vec2(0.0f, 95.0f),
                       "rear", colors::mocha::blue);
    }

    m_canvas.caption("A ring: after the last slot comes the first one again");
    m_canvas.help();
}

void QueueVisualizer::renderControls() {
    ImGui::Begin("Queue###Controls");

    // Status
    ui::StatusText(m_statusText.c_str(), "info");
    ImGui::Separator();

    // Input and operations
    ImGui::Text("Operations:");
    ImGui::PushItemWidth(150.0f);
    ImGui::InputInt("Value", &m_inputValue);
    ImGui::PopItemWidth();

    ImGui::BeginDisabled(m_queue.isFull() || isAnimating());
    if (ui::ButtonSuccess("Enqueue", ImVec2(120, 0))) {
        enqueueValue(m_inputValue);
    }
    ImGui::EndDisabled();
    ui::Tooltip("Add element to rear of queue");

    ImGui::SameLine();

    ImGui::BeginDisabled(m_queue.isEmpty() || isAnimating());
    if (ui::ButtonDanger("Dequeue", ImVec2(120, 0))) {
        dequeueValue();
    }
    ImGui::EndDisabled();
    ui::Tooltip("Remove element from front of queue");

    ImGui::BeginDisabled(m_queue.isEmpty() || isAnimating());
    if (ImGui::Button("Peek", ImVec2(120, 0))) {
        peekValue();
    }
    ImGui::EndDisabled();
    ui::Tooltip("View front element without removing");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Initialize operation
    ImGui::Text("Initialize:");
    ImGui::PushItemWidth(150.0f);
    ImGui::InputInt("Count", &m_initCount);
    if (m_initCount < 1) m_initCount = 1;
    if (m_initCount > static_cast<int>(m_queue.capacity())) {
        m_initCount = static_cast<int>(m_queue.capacity());
    }
    ImGui::PopItemWidth();

    ImGui::BeginDisabled(isAnimating());
    if (ui::ButtonPrimary("Initialize Random", ImVec2(200, 0))) {
        initializeRandom(static_cast<size_t>(m_initCount));
    }
    ImGui::EndDisabled();
    ui::Tooltip("Fill queue with random values (clears existing queue)");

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

    // Queue info
    ImGui::Text("Queue Info:");
    ImGui::Text("Size: %zu / %zu", m_queue.size(), m_queue.capacity());
    ImGui::ProgressBar(
        static_cast<float>(m_queue.size()) / static_cast<float>(m_queue.capacity()),
        ImVec2(-1, 0)
    );

    if (!m_queue.isEmpty()) {
        ImGui::Text("Front Index: %zu", m_queue.frontIndex());
        ImGui::Text("Rear Index: %zu", m_queue.rearIndex());
    }

    ImGui::End();
}

void QueueVisualizer::enqueueValue(int value) {
    // Check if queue is full
    if (m_queue.isFull()) {
        m_statusText = "Error: Queue Overflow!";
        return;
    }

    // Get the rear index before enqueueing
    size_t rearIdx = m_queue.rearIndex();

    // Enqueue to actual queue
    m_queue.enqueue(value);

    // Update status
    std::ostringstream oss;
    oss << "Enqueueing " << value << "...";
    m_statusText = oss.str();

    // Create visual element for the new value at rear position
    glm::vec2 targetPos = calculatePosition(rearIdx);

    VisualElement newElem;
    newElem.position = glm::vec2(targetPos.x + ELEMENT_WIDTH + 100.0f, targetPos.y);  // Start off-screen right
    newElem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    newElem.color = colors::semantic::elementBase;
    newElem.borderColor = m_elements.empty() ? colors::semantic::active : colors::semantic::elementBorder;
    newElem.label = std::to_string(value);
    newElem.sublabel = "";

    m_elements.push_back(newElem);

    // Animate: Slide in from right
    auto& elem = m_elements.back();
    Animation slideIn = createMoveAnimation(elem.position, targetPos, 0.4f);
    slideIn.easingFn = easing::easeOutBack;
    m_animator.enqueue(slideIn);

    // Flash green to indicate success
    Animation flashGreen = createColorAnimation(elem.color, colors::semantic::sorted, 0.2f);
    m_animator.enqueue(flashGreen);

    Animation flashBack = createColorAnimation(elem.color, colors::semantic::elementBase, 0.2f);
    flashBack.onComplete = [this, value]() {
        std::ostringstream oss;
        oss << "Enqueued " << value << " successfully";
        m_statusText = oss.str();
    };
    m_animator.enqueue(flashBack);
}

void QueueVisualizer::dequeueValue() {
    // Check if queue is empty
    if (m_queue.isEmpty()) {
        m_statusText = "Error: Queue Underflow!";
        return;
    }

    // Get the value before dequeueing
    auto value = m_queue.peek();
    if (!value) return;

    // Update status
    std::ostringstream oss;
    oss << "Dequeueing " << *value << "...";
    m_statusText = oss.str();

    // Find the element at the front (first in m_elements)
    if (m_elements.empty()) return;

    auto& elem = m_elements.front();

    // Animate: Flash red, then slide left and fade out
    Animation flashRed = createColorAnimation(elem.color, colors::semantic::error, 0.2f);
    m_animator.enqueue(flashRed);

    Animation slideOut = createMoveAnimation(
        elem.position,
        glm::vec2(elem.position.x - 150.0f, elem.position.y),
        0.4f
    );
    slideOut.easingFn = easing::easeIn;
    slideOut.onComplete = [this, value]() {
        // Remove visual element
        m_elements.erase(m_elements.begin());
        if (!m_elements.empty()) {
            m_elements.front().borderColor = colors::semantic::active;
        }

        std::ostringstream oss;
        oss << "Dequeued " << *value << " successfully";
        m_statusText = oss.str();
    };
    m_animator.enqueue(slideOut);

    // Dequeue from actual queue
    m_queue.dequeue();
}

void QueueVisualizer::peekValue() {
    auto value = m_queue.peek();
    if (value) {
        std::ostringstream oss;
        oss << "Front element: " << *value;
        m_statusText = oss.str();

        // Highlight the front element briefly
        if (!m_elements.empty()) {
            auto& elem = m_elements.front();
            glm::vec4 originalColor = elem.color;

            Animation highlight = createColorAnimation(elem.color, colors::semantic::highlight, 0.3f);
            m_animator.enqueue(highlight);

            Animation restore = createColorAnimation(elem.color, originalColor, 0.3f);
            m_animator.enqueue(restore);
        }
    }
}

void QueueVisualizer::initializeRandom(size_t count) {
    // Clear existing queue
    m_queue.clear();
    m_elements.clear();
    m_animator.clear();

    // Clamp count to capacity
    if (count > m_queue.capacity()) {
        count = m_queue.capacity();
    }

    // Update status
    std::ostringstream oss;
    oss << "Initializing queue with " << count << " random elements...";
    m_statusText = oss.str();

    // Generate random values
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);

    // Populate queue with random values
    for (size_t i = 0; i < count; ++i) {
        m_queue.enqueue(dis(gen));
    }

    // Sync visuals
    syncVisuals();

    // Animate each element appearing with a cascade effect from front to rear
    for (size_t i = 0; i < m_elements.size(); ++i) {
        auto& elem = m_elements[i];

        // Flash to show appearance
        elem.color = colors::semantic::highlight;
        Animation fadeIn = createColorAnimation(elem.color, colors::semantic::elementBase, 0.1f);
        if (i == m_elements.size() - 1) {
            fadeIn.onComplete = [this, count]() {
                std::ostringstream oss;
                oss << "Initialized queue with " << count << " random elements";
                m_statusText = oss.str();
            };
        }
        m_animator.enqueue(fadeIn);
    }

    m_canvas.resetView();
}

void QueueVisualizer::play() {
    m_animator.setPaused(false);
}

void QueueVisualizer::pause() {
    m_animator.setPaused(true);
}

void QueueVisualizer::step() {
    m_animator.finishCurrent();
}

void QueueVisualizer::reset() {
    m_animator.clear();
    m_queue.clear();
    for (int value : {10, 20, 30}) {
        m_queue.enqueue(value);
    }
    syncVisuals();
    m_canvas.resetView();
    m_statusText = "Three values to start with, 10 at the front";
}

void QueueVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string QueueVisualizer::getStatusText() const {
    return m_statusText;
}

bool QueueVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool QueueVisualizer::isPaused() const {
    return m_animator.isPaused();
}

void QueueVisualizer::syncVisuals() {
    m_elements.clear();

    // Iterate through queue elements from front to rear
    for (size_t i = 0; i < m_queue.size(); ++i) {
        size_t actualIndex = (m_queue.frontIndex() + i) % m_queue.capacity();

        VisualElement elem;
        elem.position = calculatePosition(actualIndex);
        elem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
        elem.color = colors::semantic::elementBase;
        elem.borderColor = (i == 0)
            ? colors::semantic::active  // Highlight front
            : colors::semantic::elementBorder;
        elem.label = std::to_string(m_queue.atPosition(i));
        elem.sublabel = "";

        m_elements.push_back(elem);
    }
}

glm::vec2 QueueVisualizer::calculatePosition(size_t arrayIndex) const {
    return glm::vec2(arrayIndex * (ELEMENT_WIDTH + ELEMENT_SPACING), 0.0f);
}

} // namespace dsav
