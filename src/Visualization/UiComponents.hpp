#ifndef ARBORIS_UI_COMPONENTS_HPP
#define ARBORIS_UI_COMPONENTS_HPP

#include "Visualization/ThemePalette.hpp"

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

/// Boton estilizado segun jerarquia visual (Primario, Secundario, Peligro, Exito o Fantasma).
bool styledButton(const char* label,
                  ButtonVariant variant,
                  const ThemeColors& colors,
                  const ImVec2& size = ImVec2(0.0f, 0.0f));

/// Inicia una tarjeta de seccion con fondo elevado, bordes redondeados y titulo en negrita.
bool beginSectionCard(const char* id,
                      const char* title,
                      const ThemeColors& colors,
                      const FontSet& fonts);

/// Cierra la tarjeta iniciada con beginSectionCard.
void endSectionCard();

/// Dibuja una pildora de estado compacta con borde y texto semantico.
void drawStatusPill(const char* text,
                    ImU32 accentColor,
                    const ThemeColors& colors,
                    const FontSet& fonts);

/// Dibuja un banner de retroalimentacion con fondo tintado e indicador claro.
void drawFeedbackBanner(const std::string& message, bool isError, const ThemeColors& colors);

/// Dibuja el isotipo vectorial minimalista de Arboris (arbol binario de 3 nodos).
void drawBrandIcon(ImDrawList* drawList,
                   const ImVec2& pos,
                   float size,
                   ImU32 accentColor,
                   ImU32 nodeColor);

} // namespace arboris

#endif // ARBORIS_UI_COMPONENTS_HPP
