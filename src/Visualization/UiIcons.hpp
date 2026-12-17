#ifndef ARBORIS_UI_ICONS_HPP
#define ARBORIS_UI_ICONS_HPP

#include "imgui.h"

namespace arboris {

enum class IconKind {
    Play,
    Pause,
    SkipBack,
    StepBack,
    StepForward,
    SkipForward,
    Plus,
    Minus,
    Trash,
    Search,
    Crosshair,
    Sun,
    Moon,
    Help,
    Build,
    Explore,
    Folder,
    Close,
    Check,
    Alert,
    Undo,
    Redo,
    SplitView,
    Code,
    Terminal,
    Download,
    Route
};

/// Dibuja un icono vectorial nitido con primitivas geometricas en ImDrawList.
void drawVectorIcon(ImDrawList* drawList,
                    IconKind icon,
                    const ImVec2& center,
                    float size,
                    ImU32 color);

} // namespace arboris

#endif // ARBORIS_UI_ICONS_HPP
