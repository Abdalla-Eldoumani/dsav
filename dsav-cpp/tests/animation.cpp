// Runs the animation queue the way the playback buttons drive it.
#include "animation.hpp"
#include <cmath>
#include <iostream>

static int failures = 0;

static void check(bool holds, const char* what) {
    std::cout << (holds ? "ok    " : "FAIL  ") << what << "\n";
    failures += !holds;
}

static bool near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

static dsav::Animation slide(glm::vec2& point, float target, float seconds) {
    auto animation = dsav::createMoveAnimation(point, glm::vec2(target, 0.0f), seconds);
    animation.easingFn = dsav::easing::linear;
    return animation;
}

int main() {
    glm::vec2 a(0.0f), b(0.0f);

    {
        dsav::AnimationController queue;
        queue.enqueueParallel({slide(a, 100.0f, 1.0f), slide(b, 100.0f, 2.0f)});
        queue.update(1.0f);
        check(near(a.x, 100.0f) && near(b.x, 50.0f), "animations queued together run together");
        queue.update(1.0f);
        check(near(b.x, 100.0f) && !queue.hasAnimations(), "the group ends with its longest animation");
    }

    a = b = glm::vec2(0.0f);
    {
        dsav::AnimationController queue;
        queue.enqueue(slide(a, 100.0f, 1.0f));
        queue.enqueue(slide(a, 0.0f, 1.0f));
        queue.finishCurrent();
        check(near(a.x, 100.0f) && queue.isPaused(), "a step finishes one animation and stays paused");
        queue.update(5.0f);
        check(near(a.x, 100.0f), "nothing moves while paused");
        queue.setPaused(false);
        queue.update(0.5f);
        check(near(a.x, 50.0f), "the next animation starts where the last one left off");
    }

    a = glm::vec2(0.0f);
    {
        dsav::AnimationController queue;
        queue.enqueue(slide(a, 100.0f, 1.0f));
        queue.setSpeedMultiplier(2.0f);
        queue.update(0.25f);
        check(near(a.x, 50.0f), "double speed takes half the time");
    }

    return failures != 0;
}
