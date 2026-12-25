/**
 * @file array_visualizer.cpp
 * @brief Implementation of Array visualizer
 */

#include "visualizers/array_visualizer.hpp"
#include "ui_components.hpp"
#include <sstream>
#include <random>

namespace dsav {

ArrayVisualizer::ArrayVisualizer() {
    reset();
}

void ArrayVisualizer::update(float deltaTime) {
    m_animator.update(deltaTime);
}

void ArrayVisualizer::renderVisualization() {
    size_t last = m_elements.empty() ? 0 : m_elements.size() - 1;
    m_canvas.begin(calculatePosition(0), calculatePosition(last) + glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT + 20.0f));

    for (const auto& elem : m_elements) {
        m_canvas.draw(elem);
    }

    m_canvas.caption(m_array.isEmpty() ? "The array is empty. Insert a value to start." : "");
    m_canvas.help();
}

void ArrayVisualizer::renderControls() {
    ImGui::Begin("Array###Controls");

    // Status
    ui::StatusText(m_statusText.c_str(), "info");
    ImGui::Separator();

    // Operation mode selection
    ImGui::Text("Operation Mode:");
    const char* modes[] = { "Insert", "Delete", "Search", "Access", "Update", "Initialize" };
    int currentModeIdx = static_cast<int>(m_currentMode);
    if (ImGui::Combo("##Mode", &currentModeIdx, modes, IM_ARRAYSIZE(modes))) {
        m_currentMode = static_cast<OperationMode>(currentModeIdx);
    }

    ImGui::Separator();

    // Input fields
    ImGui::Text("Parameters:");
    ImGui::PushItemWidth(150.0f);

    // Value input (for Insert, Search, Update)
    if (m_currentMode == OperationMode::Insert ||
        m_currentMode == OperationMode::Search ||
        m_currentMode == OperationMode::Update) {
        ImGui::InputInt("Value", &m_inputValue);
    }

    // Index input (for Insert, Delete, Access, Update)
    if (m_currentMode != OperationMode::Search && m_currentMode != OperationMode::Initialize) {
        ImGui::InputInt("Index", &m_inputIndex);
        if (m_inputIndex < 0) m_inputIndex = 0;
    }

    // Count input (for Initialize)
    if (m_currentMode == OperationMode::Initialize) {
        ImGui::InputInt("Count", &m_initCount);
        if (m_initCount < 1) m_initCount = 1;
        if (m_initCount > 20) m_initCount = 20;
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
            tooltipText = "Insert value at index (shifts elements right)";
            canExecute = static_cast<size_t>(m_inputIndex) <= m_array.size();
            break;
        case OperationMode::Delete:
            buttonLabel = "Delete";
            tooltipText = "Delete element at index (shifts elements left)";
            canExecute = !m_array.isEmpty() && static_cast<size_t>(m_inputIndex) < m_array.size();
            break;
        case OperationMode::Search:
            buttonLabel = "Search";
            tooltipText = "Search for value (linear search with animation)";
            canExecute = !m_array.isEmpty();
            break;
        case OperationMode::Access:
            buttonLabel = "Access";
            tooltipText = "Access element at index (highlight)";
            canExecute = !m_array.isEmpty() && static_cast<size_t>(m_inputIndex) < m_array.size();
            break;
        case OperationMode::Update:
            buttonLabel = "Update";
            tooltipText = "Update element at index with new value";
            canExecute = !m_array.isEmpty() && static_cast<size_t>(m_inputIndex) < m_array.size();
            break;
        case OperationMode::Initialize:
            buttonLabel = "Initialize Random";
            tooltipText = "Fill array with random values (clears existing array)";
            canExecute = true;
            break;
    }

    if (!canExecute) {
        ImGui::BeginDisabled();
    }

    if (ui::ButtonPrimary(buttonLabel.c_str(), ImVec2(200, 0))) {
        switch (m_currentMode) {
            case OperationMode::Insert:
                insertValue(static_cast<size_t>(m_inputIndex), m_inputValue);
                break;
            case OperationMode::Delete:
                deleteValue(static_cast<size_t>(m_inputIndex));
                break;
            case OperationMode::Search:
                searchValue(m_inputValue);
                break;
            case OperationMode::Access:
                accessValue(static_cast<size_t>(m_inputIndex));
                break;
            case OperationMode::Update:
                updateValue(static_cast<size_t>(m_inputIndex), m_inputValue);
                break;
            case OperationMode::Initialize:
                initializeRandomArray(static_cast<size_t>(m_initCount));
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

    // Array info
    ImGui::Text("Array Info:");
    ImGui::Text("Size: %zu", m_array.size());
    ImGui::Text("Capacity: %zu", m_array.capacity());

    ImGui::End();
}

void ArrayVisualizer::insertValue(size_t index, int value) {
    if (index > m_array.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    // Update status
    std::ostringstream oss;
    oss << "Inserting " << value << " at index " << index << "...";
    m_statusText = oss.str();

    // Insert into actual array
    m_array.insert(index, value);

    // Recreate all visual elements (we'll animate the shift)
    syncVisuals();

    // Animate: highlight new element
    if (index < m_elements.size()) {
        auto& newElem = m_elements[index];

        Animation flashGreen = createColorAnimation(newElem.color, colors::semantic::sorted, 0.3f);
        m_animator.enqueue(flashGreen);

        Animation flashBack = createColorAnimation(newElem.color, colors::semantic::elementBase, 0.3f);
        flashBack.onComplete = [this, value, index]() {
            std::ostringstream oss;
            oss << "Inserted " << value << " at index " << index;
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashBack);
    }
}

void ArrayVisualizer::deleteValue(size_t index) {
    if (index >= m_array.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    int value = m_array[index];

    // Update status
    std::ostringstream oss;
    oss << "Deleting element at index " << index << "...";
    m_statusText = oss.str();

    // Animate deletion
    if (index < m_elements.size()) {
        auto& elem = m_elements[index];

        Animation flashRed = createColorAnimation(elem.color, colors::semantic::error, 0.3f);
        flashRed.onComplete = [this, index, value]() {
            // Actually delete from array
            m_array.deleteAt(index);
            syncVisuals();

            std::ostringstream oss;
            oss << "Deleted " << value << " from index " << index;
            m_statusText = oss.str();
        };
        m_animator.enqueue(flashRed);
    }
}

void ArrayVisualizer::searchValue(int value) {
    if (m_array.isEmpty()) {
        m_statusText = "Error: Array is empty!";
        return;
    }

    // Update status
    std::ostringstream oss;
    oss << "Searching for " << value << "...";
    m_statusText = oss.str();

    // Animate: highlight each element being checked
    bool found = false;
    for (size_t i = 0; i < m_array.size(); ++i) {
        if (i < m_elements.size()) {
            auto& elem = m_elements[i];

            if (m_array[i] == value && !found) {
                // Found! Highlight in green
                Animation highlightFound = createColorAnimation(
                    elem.color,
                    colors::semantic::sorted,
                    0.3f
                );
                highlightFound.onComplete = [this, value, i]() {
                    std::ostringstream oss;
                    oss << "Found " << value << " at index " << i;
                    m_statusText = oss.str();
                };
                m_animator.enqueue(highlightFound);

                Animation restore = createColorAnimation(
                    elem.color,
                    colors::semantic::elementBase,
                    0.3f
                );
                m_animator.enqueue(restore);
                found = true;
                break;
            } else {
                // Checking this element
                Animation checking = createColorAnimation(
                    elem.color,
                    colors::semantic::comparing,
                    0.2f
                );
                m_animator.enqueue(checking);

                Animation restore = createColorAnimation(
                    elem.color,
                    colors::semantic::elementBase,
                    0.2f
                );
                if (i == m_array.size() - 1 && !found) {
                    restore.onComplete = [this, value]() {
                        std::ostringstream oss;
                        oss << "Value " << value << " not found in array";
                        m_statusText = oss.str();
                    };
                }
                m_animator.enqueue(restore);
            }
        }
    }
}

void ArrayVisualizer::accessValue(size_t index) {
    if (index >= m_array.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    int value = m_array[index];

    // Update status
    std::ostringstream oss;
    oss << "Accessing index " << index << ": value = " << value;
    m_statusText = oss.str();

    // Animate: highlight accessed element
    if (index < m_elements.size()) {
        auto& elem = m_elements[index];

        Animation highlight = createColorAnimation(elem.color, colors::semantic::highlight, 0.3f);
        m_animator.enqueue(highlight);

        Animation restore = createColorAnimation(elem.color, colors::semantic::elementBase, 0.3f);
        m_animator.enqueue(restore);
    }
}

void ArrayVisualizer::updateValue(size_t index, int value) {
    if (index >= m_array.size()) {
        m_statusText = "Error: Index out of range!";
        return;
    }

    int oldValue = m_array[index];

    // Update status
    std::ostringstream oss;
    oss << "Updating index " << index << " from " << oldValue << " to " << value << "...";
    m_statusText = oss.str();

    // Animate: highlight, then update
    if (index < m_elements.size()) {
        auto& elem = m_elements[index];

        Animation highlight = createColorAnimation(elem.color, colors::semantic::comparing, 0.3f);
        highlight.onComplete = [this, index, value, oldValue]() {
            // Update the actual array
            m_array.update(index, value);
            // Update the visual label
            if (index < m_elements.size()) {
                m_elements[index].label = std::to_string(value);
            }

            std::ostringstream oss;
            oss << "Updated index " << index << " from " << oldValue << " to " << value;
            m_statusText = oss.str();
        };
        m_animator.enqueue(highlight);

        Animation restore = createColorAnimation(elem.color, colors::semantic::elementBase, 0.3f);
        m_animator.enqueue(restore);
    }
}

void ArrayVisualizer::initializeRandomArray(size_t count) {
    // Clear existing array
    m_array.clear();
    m_animator.clear();

    // Update status
    std::ostringstream oss;
    oss << "Initializing array with " << count << " random elements...";
    m_statusText = oss.str();

    // Generate random values
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 99);

    // Populate array with random values
    for (size_t i = 0; i < count; ++i) {
        m_array.pushBack(dis(gen));
    }

    // Sync visuals
    syncVisuals();

    // Animate each element appearing with a cascade effect
    for (size_t i = 0; i < m_elements.size(); ++i) {
        auto& elem = m_elements[i];

        // Start with transparent/invisible color, fade in
        elem.color = colors::semantic::highlight;
        Animation fadeIn = createColorAnimation(elem.color, colors::semantic::elementBase, 0.1f);
        if (i == m_elements.size() - 1) {
            fadeIn.onComplete = [this, count]() {
                std::ostringstream oss;
                oss << "Initialized array with " << count << " random elements";
                m_statusText = oss.str();
            };
        }
        m_animator.enqueue(fadeIn);
    }

    m_canvas.resetView();
}

void ArrayVisualizer::play() {
    m_animator.setPaused(false);
}

void ArrayVisualizer::pause() {
    m_animator.setPaused(true);
}

void ArrayVisualizer::step() {
    m_animator.finishCurrent();
}

void ArrayVisualizer::reset() {
    m_animator.clear();
    m_array.clear();
    for (int value : {10, 20, 30}) {
        m_array.pushBack(value);
    }
    syncVisuals();
    m_canvas.resetView();
    m_statusText = "Three values to start with";
}

void ArrayVisualizer::setSpeed(float speed) {
    m_speed = speed;
    m_animator.setSpeedMultiplier(speed);
}

std::string ArrayVisualizer::getStatusText() const {
    return m_statusText;
}

bool ArrayVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool ArrayVisualizer::isPaused() const {
    return m_animator.isPaused();
}

void ArrayVisualizer::syncVisuals() {
    m_elements.clear();

    for (size_t i = 0; i < m_array.size(); ++i) {
        VisualElement elem;
        elem.position = calculatePosition(i);
        elem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
        elem.color = colors::semantic::elementBase;
        elem.borderColor = colors::semantic::elementBorder;
        elem.label = std::to_string(m_array[i]);
        elem.sublabel = "[" + std::to_string(i) + "]";

        m_elements.push_back(elem);
    }
}

glm::vec2 ArrayVisualizer::calculatePosition(size_t index) const {
    return glm::vec2(index * (ELEMENT_WIDTH + ELEMENT_SPACING), 0.0f);
}

} // namespace dsav
