#pragma once
#include "imgui.h"
#include <string>
#include <cstdio>
#include <cfloat>

namespace Theme {
    static const ImU32 Background    = IM_COL32(0x1a, 0x1a, 0x2e, 0xFF);
    static const ImU32 Secondary     = IM_COL32(0x16, 0x21, 0x3e, 0xFF);
    static const ImU32 Header        = IM_COL32(0x0f, 0x34, 0x60, 0xFF);
    static const ImU32 HeaderGradEnd = IM_COL32(0x53, 0x34, 0x83, 0xFF);
    static const ImU32 Accent        = IM_COL32(0xe9, 0x45, 0x60, 0xFF);
    static const ImU32 AccentDim     = IM_COL32(0xe9, 0x45, 0x60, 50);
    static const ImU32 Text          = IM_COL32(0xea, 0xea, 0xea, 0xFF);
    static const ImU32 White         = IM_COL32(0xFF, 0xFF, 0xFF, 0xFF);
    static const ImU32 DimText       = IM_COL32(0x6a, 0x6a, 0x8a, 0xFF);
    static const ImU32 Grid          = IM_COL32(0x2a, 0x2a, 0x4a, 0xFF);
    static const ImU32 GridFaint     = IM_COL32(0x22, 0x22, 0x3e, 0xFF);
    static const ImU32 White40       = IM_COL32(255, 255, 255, 40);
    static const ImU32 White30       = IM_COL32(255, 255, 255, 30);
    static const ImU32 Shadow        = IM_COL32(0, 0, 0, 50);
    static const ImU32 ShadowDark    = IM_COL32(0, 0, 0, 40);
    static const ImU32 BoxBorder     = IM_COL32(0x2e, 0x2e, 0x50, 0xFF);
    static const ImU32 TodayBg       = IM_COL32(0xe9, 0x45, 0x60, 25);
    static const ImU32 DefaultColor  = IM_COL32(0xe9, 0x45, 0x60, 0xFF);

    inline float dpiScale = 1.0f;

    static constexpr float BANNER_HEIGHT     = 90.0f;
    static constexpr float HEADER_HEIGHT     = 60.0f;
    static constexpr float TIME_GUTTER_WIDTH = 60.0f;
    static constexpr int   HOURS_DISPLAYED   = 24;
    static constexpr int   EDGE_ZONE         = 6;
    static constexpr float BOX_MARGIN        = 20.0f;
    static constexpr float BOX_GAP           = 14.0f;
    static constexpr float BOX_HEADER_HEIGHT = 30.0f;
}

namespace Fonts {
    inline ImFont* small_  = nullptr;
    inline ImFont* normal_ = nullptr;
    inline ImFont* large_  = nullptr;
    inline ImFont* huge_   = nullptr;
}

namespace DrawHelper {
    inline void TextCentered(ImDrawList* dl, ImVec2 rMin, ImVec2 rMax, ImU32 col,
                             const char* text, ImFont* font = nullptr) {
        if (!font) font = ImGui::GetFont();
        float fs = font->LegacySize;
        ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text);
        ImVec2 pos(rMin.x + (rMax.x - rMin.x - sz.x) * 0.5f,
                   rMin.y + (rMax.y - rMin.y - sz.y) * 0.5f);
        dl->AddText(font, fs, pos, col, text);
    }

    inline void TextRight(ImDrawList* dl, ImVec2 rMin, ImVec2 rMax, ImU32 col,
                           const char* text, ImFont* font = nullptr) {
        if (!font) font = ImGui::GetFont();
        float fs = font->LegacySize;
        ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text);
        dl->AddText(font, fs, ImVec2(rMax.x - sz.x, rMin.y + (rMax.y - rMin.y - sz.y) * 0.5f), col, text);
    }

    inline void TextLeft(ImDrawList* dl, ImVec2 rMin, ImVec2 rMax, ImU32 col,
                          const char* text, ImFont* font = nullptr) {
        if (!font) font = ImGui::GetFont();
        float fs = font->LegacySize;
        ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text);
        dl->AddText(font, fs, ImVec2(rMin.x, rMin.y + (rMax.y - rMin.y - sz.y) * 0.5f), col, text);
    }

    inline ImU32 ColorFromHex(const std::string& hex) {
        if (hex.size() < 7 || hex[0] != '#') return Theme::DefaultColor;
        unsigned int r, g, b;
        if (sscanf(hex.c_str() + 1, "%02x%02x%02x", &r, &g, &b) == 3)
            return IM_COL32(r, g, b, 255);
        return Theme::DefaultColor;
    }

    inline std::string ColorToHex(ImU32 col) {
        char buf[8];
        snprintf(buf, sizeof(buf), "#%02x%02x%02x",
                 (col) & 0xFF, (col >> 8) & 0xFF, (col >> 16) & 0xFF);
        return buf;
    }

    inline ImU32 WithAlpha(ImU32 col, int alpha) {
        return (col & 0x00FFFFFF) | ((ImU32)alpha << 24);
    }
}
