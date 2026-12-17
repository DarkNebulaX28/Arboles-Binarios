#ifndef ARBORIS_UI_COMPONENTS_HPP
#define ARBORIS_UI_COMPONENTS_HPP

#include "TreeCore/Structures/DynamicArray.hpp"
#include "Visualization/ThemePalette.hpp"
#include "Visualization/UiIcons.hpp"

#include "imgui.h"
#include <string>

namespace arboris {

enum class ButtonVariant {
    Primary,
    Secondary,
    Danger,
    Success,
    Ghost
};

enum class ToastKind {
    Success,
    Info,
    Error
};

/// Estado animado de toast flotante sobre el lienzo.
struct ToastState {
    std::string message;
    ToastKind kind = ToastKind::Info;
    float timer = 0.0f;
    float duration = 4.2f;
    float animT = 0.0f;
    bool visible = false;

    void show(const std::string& msg, ToastKind toastKind);
    void show(const std::string& msg, bool err);
    void update(float dt);
    void dismiss();
};

/// Boton estilizado segun jerarquia visual con transicion suave de hover.
bool styledButton(const char* label,
                  ButtonVariant variant,
                  const ThemeColors& colors,
                  const ImVec2& size = ImVec2(0.0f, 0.0f));

/// Boton con icono vectorial centrado y tooltip opcional.
bool iconButton(const char* id,
                IconKind icon,
                ButtonVariant variant,
                const ThemeColors& colors,
                const ImVec2& size,
                const char* tooltip = nullptr);

/// Boton circular esmeralda con ambient glow para Play/Pause.
bool circularIconButton(const char* id,
                        IconKind icon,
                        const ThemeColors& colors,
                        float diameter,
                        const char* tooltip = nullptr);

/// Pestanas superiores con indicador inferior esmeralda deslizante animado.
bool underlineTabs(const char* id,
                   const char* const* labels,
                   int count,
                   int& currentIndex,
                   const ThemeColors& colors,
                   const FontSet& fonts);

/// Switcher de 3 pestanas con icono + etiqueta e indicador animado para la sidebar.
bool sidebarTabs(const char* id,
                 const char* const* labels,
                 const IconKind* icons,
                 int count,
                 int& currentIndex,
                 const ThemeColors& colors,
                 const FontSet& fonts,
                 float width);

/// Selector de velocidad en pildora con fondo deslizante animado.
bool speedPillSelector(const char* id,
                       const char* const* labels,
                       const float* speeds,
                       int count,
                       float& currentSpeed,
                       const ThemeColors& colors,
                       const FontSet& fonts);

/// Dibuja chips individuales redondeados para secuencias (Salida o Cola/Pila).
void drawValueChips(const char* label,
                    const DynamicArray<int>& values,
                    ImU32 accentColor,
                    bool tintedStyle,
                    const ThemeColors& colors,
                    const FontSet& fonts,
                    std::size_t maxChips = 8);

/// Renderiza el toast flotante animado arriba al centro del lienzo.
void renderToastOverlay(ToastState& toast,
                        const ImVec2& canvasPos,
                        const ImVec2& canvasSize,
                        const ThemeColors& colors,
                        const FontSet& fonts);

/// Dibuja una pildora de estado compacta con indicador circular y borde hairline.
void drawStatusPill(const char* text,
                    ImU32 accentColor,
                    const ThemeColors& colors,
                    const FontSet& fonts);

/// Dibuja el distintivo cuadrado 28x28 con isotipo vectorial de Arboris.
void drawBrandBadge(ImDrawList* drawList,
                    const ImVec2& pos,
                    float size,
                    const ThemeColors& colors);

bool beginSectionCard(const char* id,
                      const char* title,
                      const ThemeColors& colors,
                      const FontSet& fonts);
void endSectionCard();
void drawFeedbackBanner(const std::string& message, bool isError, const ThemeColors& colors);

} // namespace arboris

#endif // ARBORIS_UI_COMPONENTS_HPP
