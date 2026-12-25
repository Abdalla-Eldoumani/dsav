/**
 * @file searching_visualizer.cpp
 * @brief Implementation of search algorithm visualizer
 */

#include "visualizers/searching_visualizer.hpp"
#include "color_scheme.hpp"
#include "ui_components.hpp"
#include "animation.hpp"
#include <algorithm>
#include <random>
#include <sstream>

namespace dsav {

SearchingVisualizer::SearchingVisualizer() {
    // Initialize with a random array
    randomizeArray();
    syncVisuals();
    m_statusText = "Pick a value to look for and press Play.";
}

void SearchingVisualizer::update(float deltaTime) {
    // Update animations
    m_animator.update(deltaTime);

    // Auto-step when playing
    if (!m_isPaused && m_isSearching) {
        m_timeSinceLastStep += deltaTime * m_speed;

        // Convert delay from ms to seconds
        float delaySeconds = m_stepDelay / 1000.0f;

        if (m_timeSinceLastStep >= delaySeconds) {
            m_timeSinceLastStep = 0.0f;
            executeStep();
        }
    }
}

void SearchingVisualizer::renderVisualization() {
    const glm::vec2 box(ELEMENT_WIDTH, ELEMENT_HEIGHT);
    m_canvas.begin(calculatePosition(0), calculatePosition(m_elements.size() - 1) + box + glm::vec2(0.0f, 20.0f));

    for (size_t i = 0; i < m_elements.size(); ++i) {
        VisualElement cell;
        cell.position = m_elements[i].position;
        cell.size = box;
        cell.color = m_elements[i].color;
        cell.borderColor = colors::semantic::elementBorder;
        cell.label = m_elements[i].label;
        cell.sublabel = std::to_string(i);
        m_canvas.draw(cell);
    }

    std::string caption = m_currentAlgorithm == Algorithm::LinearSearch ? "Linear search" : "Binary search";
    caption += " for " + std::to_string(m_target);
    m_canvas.caption(caption.c_str());
    m_canvas.help();
}

void SearchingVisualizer::renderControls() {
    ImGui::Begin("Searching###Controls");

    // The colours belong to the last search, so a new question clears them
    auto forgetSearch = [this]() {
        m_linearSearcher.reset();
        m_binarySearcher.reset();
        m_isSearching = false;
        m_isPaused = true;
        syncVisuals();
    };

    // Algorithm selection
    ImGui::Text("Algorithm:");
    static const char* algorithmNames[] = { "Linear Search", "Binary Search" };
    int currentAlgo = static_cast<int>(m_currentAlgorithm);
    if (ImGui::Combo("##Algorithm", &currentAlgo, algorithmNames, 2)) {
        m_currentAlgorithm = static_cast<Algorithm>(currentAlgo);
        reset();
    }

    ImGui::Separator();

    // Array controls
    ImGui::Text("Array Configuration:");
    if (ImGui::SliderInt("##size", &m_arraySize, 5, MAX_ARRAY_SIZE, "%d values")) {
        if (!m_isSearching) {
            randomizeArray();
        }
    }

    if (ImGui::Button("Randomize Array", ImVec2(-1, 0))) {
        randomizeArray();
    }

    if (ImGui::Button("Sort Array (for Binary Search)", ImVec2(-1, 0))) {
        sortArray();
        forgetSearch();
        m_statusText = "Array sorted for binary search";
    }

    ImGui::Separator();

    // Target input
    ImGui::Text("Search Target:");
    if (ImGui::InputInt("##target", &m_target)) {
        m_target = std::clamp(m_target, 1, MAX_VALUE);
        forgetSearch();
    }

    ImGui::Separator();

    ui::PlaybackControls(
        m_isPaused,
        [this]() { play(); },
        [this]() { pause(); },
        [this]() { step(); },
        [this]() { reset(); }
    );

    ImGui::Spacing();
    if (ui::SpeedSlider(m_speed)) {
        setSpeed(m_speed);
    }
    ImGui::Text("Delay:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200.0f);
    ImGui::SliderInt("##delay", &m_stepDelay, 10, 2000, "%d ms a step");

    ImGui::Separator();

    // Status
    ImGui::TextColored(
        colors::toImGui(colors::semantic::active),
        "Status:"
    );
    ImGui::TextWrapped("%s", m_statusText.c_str());

    // Statistics
    ImGui::Separator();
    ImGui::Text("Array Size: %zu", m_array.size());
    ImGui::Text("State: %s", m_isSearching ? "Searching" : "Idle");

    ImGui::End();
}

void SearchingVisualizer::play() {
    m_isPaused = false;
    if (!m_isSearching) {
        startSearch();
    }
    m_statusText = "Playing...";
}

void SearchingVisualizer::pause() {
    m_isPaused = true;
    m_statusText = "Paused";
}

void SearchingVisualizer::step() {
    if (!m_isSearching) {
        startSearch();
    }
    m_isPaused = true;
    executeStep();
}

void SearchingVisualizer::reset() {
    m_isPaused = true;
    m_isSearching = false;
    m_timeSinceLastStep = 0.0f;
    m_animator.clear();

    // Reset algorithm steppers
    m_linearSearcher.reset();
    m_binarySearcher.reset();

    // Regenerate random array
    randomizeArray();

    m_statusText = "A new array. Press Play to search it.";
}

void SearchingVisualizer::setSpeed(float speed) {
    m_speed = std::clamp(speed, 0.1f, 5.0f);
    m_animator.setSpeedMultiplier(m_speed);
}

std::string SearchingVisualizer::getStatusText() const {
    return m_statusText;
}

bool SearchingVisualizer::isAnimating() const {
    return m_animator.hasAnimations();
}

bool SearchingVisualizer::isPaused() const {
    return m_isPaused;
}

void SearchingVisualizer::startSearch() {
    // Binary search requires sorted array
    if (m_currentAlgorithm == Algorithm::BinarySearch) {
        sortArray();
        syncVisuals();
    }

    m_isSearching = true;
    m_isPaused = false;
    m_timeSinceLastStep = 0.0f;

    // Create appropriate stepper based on selected algorithm
    switch (m_currentAlgorithm) {
        case Algorithm::LinearSearch:
            m_linearSearcher = std::make_unique<algorithms::LinearSearchStepper>(m_array, m_target);
            m_statusText = "Starting Linear Search for " + std::to_string(m_target) + "...";
            break;
        case Algorithm::BinarySearch:
            m_binarySearcher = std::make_unique<algorithms::BinarySearchStepper>(m_array, m_target);
            m_statusText = "Starting Binary Search for " + std::to_string(m_target) + "...";
            break;
    }

    syncVisuals();
}

void SearchingVisualizer::randomizeArray() {
    m_linearSearcher.reset();
    m_binarySearcher.reset();
    m_array.clear();
    m_array.resize(m_arraySize);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(10, MAX_VALUE);

    for (int& val : m_array) {
        val = dist(gen);
    }

    // Reset searching state
    m_isSearching = false;
    m_isPaused = true;

    syncVisuals();
}

void SearchingVisualizer::sortArray() {
    std::sort(m_array.begin(), m_array.end());
}

void SearchingVisualizer::setArray(const std::vector<int>& arr) {
    m_array = arr;
    m_arraySize = static_cast<int>(arr.size());
    m_isSearching = false;
    m_isPaused = true;
    syncVisuals();
}

void SearchingVisualizer::syncVisuals() {
    m_elements.clear();
    m_elements.reserve(m_array.size());

    for (size_t i = 0; i < m_array.size(); ++i) {
        VisualSearchElement elem;
        elem.position = calculatePosition(i);
        elem.size = glm::vec2(ELEMENT_WIDTH, ELEMENT_HEIGHT);
        elem.color = colors::semantic::elementBase;
        elem.borderColor = colors::semantic::active;
        elem.label = std::to_string(m_array[i]);
        elem.value = m_array[i];
        elem.isChecked = false;
        elem.isFound = false;

        m_elements.push_back(elem);
    }

    updateColors();
}

glm::vec2 SearchingVisualizer::calculatePosition(size_t index) const {
    return glm::vec2(index * (ELEMENT_WIDTH + ELEMENT_SPACING), 0.0f);
}

void SearchingVisualizer::executeStep() {
    if (!m_isSearching) {
        return;
    }

    bool continueSearch = false;

    switch (m_currentAlgorithm) {
        case Algorithm::LinearSearch:
            if (m_linearSearcher) {
                continueSearch = m_linearSearcher->step();

                if (!continueSearch) {
                    auto state = m_linearSearcher->getState();
                    int result = m_linearSearcher->getResult();

                    if (state == algorithms::SearchState::Found) {
                        m_statusText = "Found " + std::to_string(m_target) + " at index " + std::to_string(result) + "!";
                    } else {
                        m_statusText = "Value " + std::to_string(m_target) + " not found in array.";
                    }

                    m_isSearching = false;
                    m_isPaused = true;
                } else {
                    int idx = m_linearSearcher->getCurrentIndex() - 1;     // the step moved on already
                    std::ostringstream oss;
                    oss << "Checking index " << idx << ": value = " << m_array[idx];
                    m_statusText = oss.str();
                }
            }
            break;

        case Algorithm::BinarySearch:
            if (m_binarySearcher) {
                continueSearch = m_binarySearcher->step();

                if (!continueSearch) {
                    auto state = m_binarySearcher->getState();
                    int result = m_binarySearcher->getResult();

                    if (state == algorithms::SearchState::Found) {
                        m_statusText = "Found " + std::to_string(m_target) + " at index " + std::to_string(result) + "!";
                    } else {
                        m_statusText = "Value " + std::to_string(m_target) + " not found in array.";
                    }

                    m_isSearching = false;
                    m_isPaused = true;
                } else {
                    int mid = m_binarySearcher->getMidIndex();
                    int left = m_binarySearcher->getLeftBound();
                    int right = m_binarySearcher->getRightBound();

                    std::ostringstream oss;
                    oss << "Checking middle (index " << mid << "): value = " << m_array[mid]
                        << " | Bounds: [" << left << ", " << right << "]";
                    m_statusText = oss.str();
                }
            }
            break;
    }

    // Update visuals and colors
    syncVisuals();
    updateColors();
}

void SearchingVisualizer::updateColors() {
    // The searchers keep their last answer, so the colours outlive the search
    int size = static_cast<int>(m_elements.size());
    auto paint = [&](int index, const glm::vec4& color) {
        if (index >= 0 && index < size) {
            m_elements[index].color = color;
        }
    };

    if (m_linearSearcher) {
        // A step that didn't find it has already moved on to the next index
        int looked = m_linearSearcher->getCurrentIndex() - 1;
        for (int i = 0; i <= looked; ++i) {
            paint(i, i == looked && m_isSearching ? colors::semantic::comparing : colors::semantic::textDim);
        }
        paint(m_linearSearcher->getResult(), colors::semantic::sorted);
    }

    if (m_binarySearcher) {
        // Everything outside the bounds is ruled out
        for (int i = 0; i < size; ++i) {
            if (i < m_binarySearcher->getLeftBound() || i > m_binarySearcher->getRightBound()) {
                paint(i, colors::semantic::textDim);
            }
        }
        if (m_isSearching) {
            paint(m_binarySearcher->getMidIndex(), colors::semantic::comparing);
        }
        paint(m_binarySearcher->getResult(), colors::semantic::sorted);
    }
}

} // namespace dsav
