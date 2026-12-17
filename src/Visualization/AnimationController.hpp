#ifndef ARBORIS_ANIMATION_CONTROLLER_HPP
#define ARBORIS_ANIMATION_CONTROLLER_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

/// Controlador temporal de la traza de pasos AnimationStep (reproducir, pausar, paso a paso).
class AnimationController {
public:
    void loadTrace(const std::string& title,
                   const DynamicArray<AnimationStep>& trace,
                   bool autoPlay = true);
    void clear() noexcept;

    void update(float deltaSeconds);
    void play() noexcept;
    void pause() noexcept;
    void togglePlayPause() noexcept;
    void stepForward() noexcept;
    void stepBackward() noexcept;
    void jumpToStart() noexcept;
    void jumpToEnd() noexcept;

    void setSpeed(float speed) noexcept;
    float speed() const noexcept;

    bool hasTrace() const noexcept;
    bool isPlaying() const noexcept;
    std::size_t currentStepIndex() const noexcept;
    std::size_t totalSteps() const noexcept;
    const AnimationStep* currentStep() const noexcept;
    const std::string& operationTitle() const noexcept;

    bool isKeyInFrontier(int key) const noexcept;
    bool isKeyVisited(int key) const noexcept;

private:
    std::string title_;
    DynamicArray<AnimationStep> trace_;
    std::size_t currentIndex_ = 0;
    bool playing_ = false;
    float speed_ = 1.0f;
    float elapsed_ = 0.0f;
};

} // namespace arboris

#endif // ARBORIS_ANIMATION_CONTROLLER_HPP
