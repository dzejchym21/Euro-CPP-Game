#pragma once
#include "raylib.h"
#include "GameAssets.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <string>

enum class TournamentSelectAction {
    None,
    Back,
    StartTournament
};

class TournamentSelectScreen {
private:
    int selectedTeamIdx = 0;
    int aiOptionIdx = 1;

    static std::string toUpper(std::string s) {
        for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return s;
    }

    static int wrapIndex(int idx, int delta, int count) {
        if (count <= 0) return 0;
        return (idx + delta + count) % count;
    }

    static void drawArrowRow(Font font, Vector2 mouse, Rectangle rowRect, const char* text, float fontSize) {
        bool hovered = CheckCollisionPointRec(mouse, rowRect);
        Color textColor = hovered ? GOLD : WHITE;
        Color arrowColor = hovered ? GOLD : Fade(WHITE, 0.75f);

        Vector2 txtSize = MeasureTextEx(font, text, fontSize, 2.0f);
        float centerX = rowRect.x + rowRect.width * 0.5f;
        float textY = rowRect.y + (rowRect.height - txtSize.y) * 0.5f;

        DrawTextEx(font, "<", { rowRect.x + 12.0f, textY }, fontSize, 2.0f, arrowColor);
        DrawTextEx(font, text, { centerX - txtSize.x * 0.5f, textY }, fontSize, 2.0f, textColor);
        DrawTextEx(font, ">", { rowRect.x + rowRect.width - 26.0f, textY }, fontSize, 2.0f, arrowColor);
    }

    static int handleArrowRowClick(Vector2 mouse, Rectangle rowRect) {
        if (!CheckCollisionPointRec(mouse, rowRect) || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return 0;
        }
        float midX = rowRect.x + rowRect.width * 0.5f;
        return (mouse.x < midX) ? -1 : 1;
    }

    void drawStars(float centerX, float y, int stars) const {
        const float spacing = 26.0f;
        const float startX = centerX - (4.0f * spacing) * 0.5f;
        for (int i = 0; i < 5; ++i) {
            Color c = (i < stars) ? GOLD : Fade(WHITE, 0.25f);
            DrawPoly({ startX + i * spacing, y }, 5, 10.0f, -90.0f, c);
        }
    }

public:
    TournamentSelectAction updateAndDraw(const GameAssets& assets, Vector2 virtualMouse, int vWidth = 1280, int vHeight = 720) {
        const auto& codes = assets.getTeamCodes();
        if (codes.empty()) return TournamentSelectAction::None;

        selectedTeamIdx = std::clamp(selectedTeamIdx, 0, static_cast<int>(codes.size()) - 1);
        const std::string& selectedCode = codes[selectedTeamIdx];
        const TeamPreset& selectedPreset = assets.getPreset(selectedCode);
        Font font = assets.getFont();

        Texture2D bg = assets.getMenuBg();
        Texture2D groupBg = assets.getGroupBg();
        Texture2D logo = assets.getEuroLogo();
        if (bg.id > 0) {
            DrawTexturePro(bg,
                           { 0.0f, 0.0f, static_cast<float>(bg.width), static_cast<float>(bg.height) },
                           { 0.0f, 0.0f, static_cast<float>(vWidth), static_cast<float>(vHeight) },
                           { 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            ClearBackground(Color{ 65, 12, 72, 255 });
        }

        if (groupBg.id > 0) {
            DrawTexturePro(groupBg,
                {0.0f, 0.0f, static_cast<float>(groupBg.width), static_cast<float>(groupBg.height) },
                {400.0f, 60.0f, 800.0f, 620.0f},
                { 0.0f, 0.0f }, 0.0f, WHITE
            );
        }

        if (logo.id > 0) {
            DrawTexturePro(logo,
                {0.0f, 0.0f, static_cast<float>(logo.width), static_cast<float>(logo.height) },
                {55.0f, 35.0f, 120.0f, 120.0f},
                {0.0f, 0.0f}, 0.0f, WHITE
            );
        }

        const char* groupsHeader = "TOURNAMENT GROUPS";
        Vector2 headerLength = MeasureTextEx(font, groupsHeader, 40.0f, 2.0f);
        DrawTextEx(font, groupsHeader, {800.0f - headerLength.x / 2.0f, 87.0f}, 40.0f, 2.0f, WHITE);

        Rectangle cardRect = { 55.0f, 200.0f, 300.0f, 365.0f };
        DrawRectangleRounded(cardRect, 0.12f, 12, Fade(BLACK, 0.60f));
        DrawRectangleRoundedLinesEx(cardRect, 0.12f, 12, 2.0f, Fade(GOLD, 0.45f));

        float cardCenterX = cardRect.x + cardRect.width * 0.5f;

        if (selectedPreset.flagLeftTex.id > 0) {
            float targetW = 190.0f;
            float scale = targetW / static_cast<float>(selectedPreset.flagLeftTex.width);
            float drawW = selectedPreset.flagLeftTex.width * scale;
            float drawH = selectedPreset.flagLeftTex.height * scale;
            DrawTexturePro(selectedPreset.flagLeftTex,
                           { 0.0f, 0.0f, static_cast<float>(selectedPreset.flagLeftTex.width), static_cast<float>(selectedPreset.flagLeftTex.height) },
                           { cardCenterX - drawW * 0.5f, cardRect.y + 24.0f, drawW, drawH },
                           { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        drawStars(cardCenterX, cardRect.y + 190.0f, static_cast<int>(std::round(selectedPreset.rating / 20.0f)));

        const char* ratingTxt = TextFormat("RATING: %zu", selectedPreset.rating);
        Vector2 ratingSz = MeasureTextEx(font, ratingTxt, 16.0f, 1.5f);
        DrawTextEx(font, ratingTxt,
                   { cardCenterX - ratingSz.x * 0.5f, cardRect.y + 210.0f },
                   16.0f, 1.5f, Fade(WHITE, 0.78f));

        Rectangle teamRow = { cardRect.x + 12.0f, cardRect.y + 238.0f, cardRect.width - 24.0f, 44.0f };
        std::string upperName = toUpper(selectedPreset.name);
        drawArrowRow(font, virtualMouse, teamRow, upperName.c_str(), 24.0f);
        int teamDelta = handleArrowRowClick(virtualMouse, teamRow);
        if (teamDelta != 0) {
            selectedTeamIdx = wrapIndex(selectedTeamIdx, teamDelta, static_cast<int>(codes.size()));
        }

        const char* aiLabels[] = { "EASY", "MEDIUM", "HARD" };
        Rectangle diffRow = { cardRect.x + 22.0f, cardRect.y + 295.0f, cardRect.width - 44.0f, 40.0f };
        DrawRectangleRounded(diffRow, 0.3f, 8, Fade(WHITE, 0.08f));
        const char* diffText = TextFormat("AI: %s", aiLabels[aiOptionIdx]);
        drawArrowRow(font, virtualMouse, diffRow, diffText, 20.0f);
        int diffDelta = handleArrowRowClick(virtualMouse, diffRow);
        if (diffDelta != 0) {
            aiOptionIdx = wrapIndex(aiOptionIdx, diffDelta, 4);
        }

        constexpr std::array<char, 4> kGroups = {'A', 'B', 'C', 'D'};
        float gridStartX = 435.0f;
        float gridStartY = 155.0f;
        float colWidth = 370.0f;
        float rowHeight = 245.0f;

        for (int gIdx = 0; gIdx < 4; ++gIdx) {
            char groupChar = kGroups[gIdx];
            int col = gIdx % 2;
            int row = gIdx / 2;

            float gx = gridStartX + col * colWidth;
            float gy = gridStartY + row * rowHeight;

            const char* grpHeader = TextFormat("GROUP %c", groupChar);
            DrawTextEx(font, grpHeader, { gx + 137.5f, gy }, 22.0f, 2.0f, GOLD);

            int slot = 0;
            for (int i = 0; i < static_cast<int>(codes.size()); ++i) {
                const TeamPreset& p = assets.getPreset(codes[i]);
                if (p.group != groupChar) continue;

                float itemY = gy + 32.0f + slot * 46.0f;
                Rectangle barRect = { gx + 50.0f, itemY, 275.0f, 36.0f };
                bool isSelected = (i == selectedTeamIdx);
                bool isHovered = CheckCollisionPointRec(virtualMouse, barRect);

                if (isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    selectedTeamIdx = i;
                }

                Color bgFill = isSelected ? Fade(GOLD, 0.28f) : (isHovered ? Fade(WHITE, 0.14f) : Fade(BLACK, 0.45f));
                Color border = isSelected ? GOLD : Fade(WHITE, 0.15f);
                DrawRectangleRounded(barRect, 0.25f, 6, bgFill);
                DrawRectangleRoundedLinesEx(barRect, 0.25f, 6, isSelected ? 2.0f : 1.0f, border);

                if (p.flagLeftTex.id > 0) {
                    float fW = 56.0f;
                    float fScale = fW / static_cast<float>(p.flagLeftTex.width);
                    float fH = p.flagLeftTex.height * fScale;
                    DrawTexturePro(p.flagLeftTex,
                                   { 0.0f, 0.0f, static_cast<float>(p.flagLeftTex.width), static_cast<float>(p.flagLeftTex.height) },
                                   { gx + 30.0f, itemY + (36.0f - fH) * 0.5f, fW, fH },
                                   { 0.0f, 0.0f }, 0.0f, WHITE);
                }

                std::string teamUpper = toUpper(p.name);
                float barCenterX = barRect.x + barRect.width / 2.0f;
                Vector2 textLength = MeasureTextEx(font, teamUpper.c_str(), 20.0f, 1.5f);
                DrawTextEx(font, teamUpper.c_str(), { barCenterX - textLength.x / 2.0f, itemY + 8.0f }, 20.0f, 1.5f, isSelected ? GOLD : WHITE);

                ++slot;
            }
        }
        Rectangle backBtn = { 55.0f, 625.0f, 138.0f, 52.0f };
        Rectangle playBtn = { 217.0f, 625.0f, 138.0f, 52.0f };

        bool backHover = CheckCollisionPointRec(virtualMouse, backBtn);
        DrawRectangleRounded(backBtn, 0.3f, 10, backHover ? Fade(BLACK, 0.9f) : Fade(BLACK, 0.75f));
        DrawRectangleRoundedLinesEx(backBtn, 0.3f, 10, 2.0f, backHover ? GOLD : Fade(WHITE, 0.4f));
        Vector2 backTxt = MeasureTextEx(font, "BACK", 22.0f, 2.0f);
        DrawTextEx(font, "BACK", { backBtn.x + (backBtn.width - backTxt.x) * 0.5f, backBtn.y + (backBtn.height - backTxt.y) * 0.5f }, 22.0f, 2.0f, backHover ? GOLD : WHITE);

        bool playHover = CheckCollisionPointRec(virtualMouse, playBtn);
        Color playFill = playHover ? Color{ 165, 32, 130, 255 } : Color{ 125, 20, 98, 255 };
        DrawRectangleRounded(playBtn, 0.3f, 10, playFill);
        DrawRectangleRoundedLinesEx(playBtn, 0.3f, 10, 2.5f, GOLD);
        Vector2 playTxt = MeasureTextEx(font, "PLAY", 24.0f, 2.0f);
        DrawTextEx(font, "PLAY", { playBtn.x + (playBtn.width - playTxt.x) * 0.5f, playBtn.y + (playBtn.height - playTxt.y) * 0.5f }, 24.0f, 2.0f, GOLD);

        if (backHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return TournamentSelectAction::Back;
        if ((playHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER)) {
            return TournamentSelectAction::StartTournament;
        }

        return TournamentSelectAction::None;
    }

    std::string getSelectedTeamCode(const GameAssets& assets) const {
        return assets.getTeamCodes()[selectedTeamIdx];
    }

    AiDifficulty getSelectedDifficulty() const {
        switch (aiOptionIdx) {
            case 0: return AiDifficulty::Easy;
            case 1: return AiDifficulty::Medium;
            case 2: return AiDifficulty::Hard;
            default: return AiDifficulty::Medium;
        }
    }
};