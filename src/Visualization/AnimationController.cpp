#include "Visualization/AnimationController.hpp"

namespace arboris {

namespace {

constexpr float kBaseStepDurationSeconds = 0.65f;

bool arrayContains(const DynamicArray<int>& arr, int target) noexcept {
    for (std::size_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == target) {
            return true;
        }
    }
    return false;
}

} // namespace

void AnimationController::loadTrace(const std::string& title,
                                    const DynamicArray<AnimationStep>& trace,
                                    bool autoPlay) {
    title_ = title;
    trace_ = trace;
    currentIndex_ = 0;
    elapsed_ = 0.0f;
    playing_ = autoPlay && !trace_.isEmpty();
}

void AnimationController::clear() noexcept {
    title_.clear();
    trace_.clear();
    currentIndex_ = 0;
    playing_ = false;
    elapsed_ = 0.0f;
}

void AnimationController::update(float deltaSeconds) {
    if (!playing_ || trace_.isEmpty()) {
        return;
    }

    if (currentIndex_ + 1 >= trace_.size()) {
        playing_ = false;
        return;
    }

    elapsed_ += deltaSeconds * speed_;
    const float threshold = kBaseStepDurationSeconds;
    while (elapsed_ >= threshold && currentIndex_ + 1 < trace_.size()) {
        elapsed_ -= threshold;
        ++currentIndex_;
    }

    if (currentIndex_ + 1 >= trace_.size()) {
        playing_ = false;
    }
}

void AnimationController::play() noexcept {
    if (trace_.isEmpty()) {
        return;
    }
    if (currentIndex_ + 1 >= trace_.size()) {
        currentIndex_ = 0;
        elapsed_ = 0.0f;
    }
    playing_ = true;
}

void AnimationController::pause() noexcept {
    playing_ = false;
}

void AnimationController::togglePlayPause() noexcept {
    if (playing_) {
        pause();
    } else {
        play();
    }
}

void AnimationController::stepForward() noexcept {
    playing_ = false;
    if (!trace_.isEmpty() && currentIndex_ + 1 < trace_.size()) {
        ++currentIndex_;
        elapsed_ = 0.0f;
    }
}

void AnimationController::stepBackward() noexcept {
    playing_ = false;
    if (currentIndex_ > 0) {
        --currentIndex_;
        elapsed_ = 0.0f;
    }
}

void AnimationController::jumpToStart() noexcept {
    playing_ = false;
    currentIndex_ = 0;
    elapsed_ = 0.0f;
}

void AnimationController::jumpToEnd() noexcept {
    playing_ = false;
    if (!trace_.isEmpty()) {
        currentIndex_ = trace_.size() - 1;
    }
    elapsed_ = 0.0f;
}

void AnimationController::setSpeed(float speed) noexcept {
    if (speed < 0.25f) {
        speed_ = 0.25f;
    } else if (speed > 4.0f) {
        speed_ = 4.0f;
    } else {
        speed_ = speed;
    }
}

float AnimationController::speed() const noexcept {
    return speed_;
}

bool AnimationController::hasTrace() const noexcept {
    return !trace_.isEmpty();
}

bool AnimationController::isPlaying() const noexcept {
    return playing_;
}

std::size_t AnimationController::currentStepIndex() const noexcept {
    return currentIndex_;
}

std::size_t AnimationController::totalSteps() const noexcept {
    return trace_.size();
}

const AnimationStep* AnimationController::currentStep() const noexcept {
    if (trace_.isEmpty() || currentIndex_ >= trace_.size()) {
        return nullptr;
    }
    return &trace_[currentIndex_];
}

const std::string& AnimationController::operationTitle() const noexcept {
    return title_;
}

bool AnimationController::isKeyInFrontier(int key) const noexcept {
    const AnimationStep* step = currentStep();
    if (step == nullptr) {
        return false;
    }
    return arrayContains(step->frontier, key);
}

bool AnimationController::isKeyVisited(int key) const noexcept {
    const AnimationStep* step = currentStep();
    if (step == nullptr) {
        return false;
    }
    return arrayContains(step->visitedSequence, key);
}

} // namespace arboris
