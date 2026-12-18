#pragma once
#include "raylib.h"
#include "GameAssets.hpp"
#include "Tournament.hpp"
#include <algorithm>
#include <array>

enum class HubAction {
    None,
    BackToMenu,
    PlayNextMatch,
    SimulateRest
};

class TournamentHubScreen {
private:
    int viewedGroupIdx = 0;
    int formIdx = 0;
    int durationOptionIdx = 0;

    static constexpr std::array<Formation, 4> kFormations = {
        Formation::F1_2_2,
        Formation::F1_3_1,
        Formation::F1_1_1_2,
        Formation::F1_2_1_1
    };

    static const char* formationToString(Formation f) {
        switch (f) {
            case Formation::F1_2_2:   return "1-2-2";
            case Formation::F1_3_1:   return "1-3-1";
            case Formation::F1_1_1_2: return "1-1-1-2";
            case Formation::F1_2_1_1: return "1-2-1-1";
            default:                  return "1-2-2";
        }
    }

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

    static void drawStars(float centerX, float y, int stars) {
        const float spacing = 18.0f;
        const float startX = centerX - (4.0f * spacing) * 0.5f;
        for (int i = 0; i < 5; ++i) {
            Color c = (i < stars) ? GOLD : Fade(WHITE, 0.25f);
            DrawPoly({ startX + i * spacing, y }, 5, 7.0f, -90.0f, c);
        }
    }

    static void drawFlagFit(Texture2D tex, Rectangle bounds) {
        if (tex.id == 0) return;
        float scale = std::min(bounds.width / tex.width, bounds.height / tex.height);
        float w = tex.width * scale;
        float h = tex.height * scale;
        DrawTexturePro(tex,
                       { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) },
                       { bounds.x + (bounds.width - w) * 0.5f, bounds.y + (bounds.height - h) * 0.5f, w, h },
                       { 0.0f, 0.0f }, 0.0f, WHITE);
    }

    static void drawDashedLine(float x1, float x2, float y, Color color) {
        for (float x = x1; x < x2; x += 14.0f) {
            DrawLineEx({ x, y }, { std::min(x + 7.0f, x2), y }, 1.5f, color);
        }
    }

    const char* getStageLabel(TournamentStage stage) const {
        switch (stage) {
            case TournamentStage::GroupStage:    return "UEFA EURO 2012  *  GROUP STAGE";
            case TournamentStage::QuarterFinals: return "UEFA EURO 2012  *  QUARTER FINALS";
            case TournamentStage::SemiFinals:    return "UEFA EURO 2012  *  SEMI FINALS";
            case TournamentStage::Final:         return "UEFA EURO 2012  *  FINAL";
            case TournamentStage::Completed:     return "UEFA EURO 2012  *  SUMMARY";
        }
        return "";
    }

    void drawGroupTablePanel(const GameAssets& assets, const Tournament& tour, Vector2 mouse, Rectangle panel) {
        Font font = assets.getFont();
        constexpr std::array<char, 4> kGroups = {'A', 'B', 'C', 'D'};
        char currentGroupChar = kGroups[viewedGroupIdx];
        const Group& grp = tour.getGroup(currentGroupChar);

        Texture2D groupTex = assets.getGroupBg();
        DrawTexturePro(groupTex,
            { 0.0f, 0.0f, static_cast<float>(groupTex.width), static_cast<float>(groupTex.height) },
            panel,
            { 0.0f, 0.0f }, 0.0f, WHITE
            );

        Rectangle grpHeaderRec = { 137.5f, 120.0f, panel.width - 160.0f, 40.0f };
        const char* grpTitle = TextFormat("GROUP %c", currentGroupChar);
        drawArrowRow(font, mouse, grpHeaderRec, grpTitle, 28.0f);
        int delta = handleArrowRowClick(mouse, grpHeaderRec);
        if (delta != 0) {
            viewedGroupIdx = wrapIndex(viewedGroupIdx, delta, 4);
        }

        float colY = panel.y + 60.0f;
        Color hdrCol = Fade(GREEN, 0.65f);
        DrawTextEx(font, "POS", { panel.x + 60.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "TEAM", { panel.x + 185.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "P", { panel.x + 400.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "W", { panel.x + 435.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "D", { panel.x + 470.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "L", { panel.x + 505.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "GOALS", { panel.x + 530.0f, colY }, 20.0f, 1.5f, hdrCol);
        DrawTextEx(font, "PTS", { panel.x + 598.0f, colY }, 20.0f, 1.5f, hdrCol);

        for (int i = 0; i < 4; ++i) {
            const GroupStanding& row = grp.standings[i];
            const TeamPreset& preset = assets.getPreset(row.teamCode);
            bool isAdvancing = ( i < 2 );
            bool isUser = (row.teamCode == tour.getUserTeamCode());

            float rowY = panel.y + 92.0f + i * 64.0f + (i >= 2 ? 18.0f : 0.0f);
            Rectangle rowRect = { panel.x + 60.0f , rowY, panel.width - 125.0f, 48.0f };

            Color rowBg = isAdvancing ? Color{ 42, 92, 58, 175 } : Fade(WHITE, 0.06f);
            Color rowBorder = isUser ? GOLD : (isAdvancing ? Color{ 94, 148, 94, 255 } : Color{ 102, 24, 62, 255 });
            DrawRectangleRounded(rowRect, 0.2f, 8, rowBg);
            DrawRectangleRoundedLinesEx(rowRect, 0.2f, 8, isUser ? 2.0f : 1.0f, rowBorder);

            const char* posTxt = TextFormat("%d", i + 1);
            DrawTextEx(font, posTxt, { rowRect.x + 10.0f, rowRect.y + 13.0f} , 28.0f, 1.5f, WHITE);

            drawFlagFit(preset.flagLeftTex, { rowRect.x + 48.0f, rowRect.y + 6.0f, 46.0f, 36.0f });
            std::string nameUpper = toUpper(preset.name);
            DrawTextEx(font, nameUpper.c_str(), { rowRect.x + 106.0f, rowRect.y + 13.0f }, 28.0f, 1.5f, WHITE);

            float textY = rowRect.y + 13.0f;
            DrawTextEx(font, TextFormat("%d", row.played), { panel.x + 400.0f, textY }, 28.0f, 1.5f, WHITE);
            DrawTextEx(font, TextFormat("%d", row.wins), { panel.x + 435.0f, textY }, 28.0f, 1.5f, WHITE);
            DrawTextEx(font, TextFormat("%d", row.draws), { panel.x + 470.0f, textY }, 28.0f, 1.5f, WHITE);
            DrawTextEx(font, TextFormat("%d", row.loses), { panel.x + 505.0f, textY }, 28.0f, 1.5f, WHITE);
            DrawTextEx(font, TextFormat("%d:%d", row.goalsFor, row.goalsAgainst), { panel.x + 540.0f, textY }, 28.0f, 1.5f, WHITE);
            DrawTextEx(font, TextFormat("%d", row.points), { panel.x + 602.0f, textY }, 28.0f, 1.5f, WHITE);

            if (i == 1) {
                float lineY = rowRect.y + rowRect.height + 16.0f;
                const char* cutTxt = "QUARTERFINALS";
                Vector2 cutSz = MeasureTextEx(font, cutTxt, 13.0f, 1.5f);
                float midX = panel.x + panel.width * 0.5f;
                drawDashedLine(panel.x + 60.0f, midX - cutSz.x * 0.5f - 10.0f, lineY, Color{ 110, 210, 135, 180 });
                DrawTextEx(font, cutTxt, { midX - cutSz.x * 0.5f, lineY - 6.0f }, 13.0f, 1.5f, Color{ 130, 225, 150, 220 });
                drawDashedLine(midX + cutSz.x * 0.5f + 10.0f, panel.x + panel.width - 60.0f, lineY, Color{ 110, 210, 135, 180 });
            }
        }
    }

public:
    // HELP!
    void updateAndDraw(const GameAssets& assets, const Tournament& tour, Vector2 mouse, int vWidth = 1280, int vHeight = 720) {
        Texture2D menuBg = assets.getMenuBg();
        DrawTexturePro(menuBg,
            { 0.0f, 0.0f, static_cast<float>(menuBg.width), static_cast<float>(menuBg.height) },
            { 0.0f, 0.0f, static_cast<float>(vWidth), static_cast<float>(vHeight)},
            { 0.0f, 0.0f }, 0.0f, WHITE);


        Rectangle mainPanel = { 55.0f, 110.0f, 700.0f, 405.0f };
        drawGroupTablePanel(assets, tour, mouse, mainPanel);
    }
};