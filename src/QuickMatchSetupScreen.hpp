#pragma once
#include <cmath>
#include <array>
#include "raylib.h"
#include "GameAssets.hpp"
#include "Match.hpp"

enum class SetupAction {
    None,
    Back,
    StartMatch
};

class QuickMatchSetupScreen {
private:
    int leftTeamIdx = 0;
    int rightTeamIdx = 1;

    int leftFormIdx = 0;
    int rightFormIdx = 0;

    int aiOptionIdx = 1;
    int durationOptionIdx = 1;
    bool extraTime = true;

    static constexpr std::array<Formation, 4> kFormations = {
        Formation::F1_2_2,
        Formation::F1_3_1,
        Formation::F1_1_1_2,
        Formation::F1_2_1_1,
    };

    static const char* formationToString(Formation f) {
        switch (f) {
            case Formation::F1_2_2:   return "1-2-2";
            case Formation::F1_3_1:   return "1-3-1";
            case Formation::F1_2_1_1: return "1-2-1-1";
            case Formation::F1_1_1_2: return "1-1-1-2";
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

    void drawStars(float centerX, float y, int stars) const {
        const float spacing = 26.0f;
        const float startX = centerX - (4.0f * spacing) * 0.5f;
        for (int i = 0; i < 5; ++i) {
            Color c = (i < stars) ? GOLD : Fade(WHITE, 0.25f);
            DrawPoly({ startX + i * spacing, y }, 5, 10.0f, -90.0f, c);
        }
    }

    void drawTeamCard(const GameAssets& assets, Vector2 mouse, Rectangle cardRect,
                      int& teamIdx, int& formIdx, bool isLeftSide) const {
        const auto& codes = assets.getTeamCodes();
        if (codes.empty()) return;

        const TeamPreset& preset = assets.getPreset(codes[teamIdx]);
        Font font = assets.getFont();

        DrawRectangleRounded(cardRect, 0.12f, 12, Fade(BLACK, 0.60f));
        DrawRectangleRoundedLinesEx(cardRect, 0.12f, 12, 2.0f, Fade(WHITE, 0.25f));

        float centerX = cardRect.x + cardRect.width * 0.5f;

        Texture2D flag = isLeftSide ? preset.flagLeftTex : preset.flagRightTex;
        if (flag.id > 0) {
            float targetW = 195.0f;
            float scale = targetW / static_cast<float>(flag.width);
            float drawW = flag.width * scale;
            float drawH = flag.height * scale;
            DrawTexturePro(flag,
                           { 0.0f, 0.0f, static_cast<float>(flag.width), static_cast<float>(flag.height) },
                           { centerX - drawW * 0.5f, cardRect.y + 24.0f, drawW, drawH },
                           { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        drawStars(centerX, cardRect.y + 205.0f, std::round(preset.rating / 20.0f));

        Rectangle teamRow = { cardRect.x + 14.0f, cardRect.y + 230.0f, cardRect.width - 28.0f, 44.0f };
        std::string upperName = toUpper(preset.name);
        drawArrowRow(font, mouse, teamRow, upperName.c_str(), 26.0f);
        int teamDelta = handleArrowRowClick(mouse, teamRow);
        if (teamDelta != 0) {
            teamIdx = wrapIndex(teamIdx, teamDelta, static_cast<int>(codes.size()));
        }

        Rectangle formRow = { cardRect.x + 30.0f, cardRect.y + 292.0f, cardRect.width - 60.0f, 38.0f };
        DrawRectangleRounded(formRow, 0.3f, 8, Fade(WHITE, 0.08f));
        const char* formLabel = TextFormat("FORM: %s", formationToString(kFormations[formIdx]));
        drawArrowRow(font, mouse, formRow, formLabel, 20.0f);
        int formDelta = handleArrowRowClick(mouse, formRow);
        if (formDelta != 0) {
            formIdx = wrapIndex(formIdx, formDelta, static_cast<int>(kFormations.size()));
        }
    }

    void drawOptionPill(Font font, Vector2 mouse, Rectangle rect, const char* label, const char* value, int& idx, int count) const {
        DrawRectangleRounded(rect, 0.25f, 10, Fade(BLACK, 0.80f));
        DrawRectangleRoundedLinesEx(rect, 0.25f, 10, 1.5f, Fade(GOLD, 0.45f));

        Vector2 lblSize = MeasureTextEx(font, label, 15.0f, 1.5f);
        DrawTextEx(font, label, { rect.x + (rect.width - lblSize.x) * 0.5f, rect.y + 7.0f }, 15.0f, 1.5f, GOLD);

        Rectangle valRow = { rect.x + 8.0f, rect.y + 25.0f, rect.width - 16.0f, 34.0f };
        drawArrowRow(font, mouse, valRow, value, 21.0f);
        int delta = handleArrowRowClick(mouse, valRow);
        if (delta != 0) {
            idx = wrapIndex(idx, delta, count);
        }
    }

public:
    void syncInitialFormations(const GameAssets& assets) {
        const auto& codes = assets.getTeamCodes();
        if (codes.empty()) return;
        leftTeamIdx = std::clamp(leftTeamIdx, 0, static_cast<int>(codes.size()) - 1);
        rightTeamIdx = std::clamp(rightTeamIdx, 0, static_cast<int>(codes.size()) - 1);
        if (leftTeamIdx == rightTeamIdx && codes.size() > 1) {
            rightTeamIdx = (leftTeamIdx + 1) % static_cast<int>(codes.size());
        }
    }

    SetupAction updateAndDraw(const GameAssets& assets, Vector2 virtualMouse, int vWidth = 1280, int vHeight = 720) {
        Font font = assets.getFont();
        Texture2D bg = assets.getMenuBg();

        if (bg.id > 0) {
            DrawTexturePro(bg,
                           { 0.0f, 0.0f, static_cast<float>(bg.width), static_cast<float>(bg.height) },
                           { 0.0f, 0.0f, static_cast<float>(vWidth), static_cast<float>(vHeight) },
                           { 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            ClearBackground(Color{ 65, 12, 72, 255 });
        }

        Rectangle leftCard  = { 115.0f, 145.0f, 305.0f, 355.0f };
        Rectangle rightCard = { vWidth - 420.0f, 145.0f, 305.0f, 355.0f };

        int prevLeft = leftTeamIdx;
        int prevRight = rightTeamIdx;
        drawTeamCard(assets, virtualMouse, leftCard, leftTeamIdx, leftFormIdx, true);
        drawTeamCard(assets, virtualMouse, rightCard, rightTeamIdx, rightFormIdx, false);

        int totalTeams = static_cast<int>(assets.getTeamCodes().size());
        if (totalTeams > 1 && leftTeamIdx == rightTeamIdx) {
            if (leftTeamIdx != prevLeft) {
                leftTeamIdx = wrapIndex(leftTeamIdx, (leftTeamIdx - prevLeft + totalTeams) % totalTeams == 1 ? 1 : -1, totalTeams);
            } else if (rightTeamIdx != prevRight) {
                rightTeamIdx = wrapIndex(rightTeamIdx, (rightTeamIdx - prevRight + totalTeams) % totalTeams == 1 ? 1 : -1, totalTeams);
            }
        }

        const char* aiLabels[] = { "AI: EASY", "AI: MEDIUM", "AI: HARD"};
        const char* durLabels[] = { "1 MIN", "1.5 MIN", "3 MIN" };
        int extraIdx = extraTime ? 1 : 0;
        const char* extraLabels[] = { "OFF", "ON" };

        float pillW = 320.0f;
        float pillH = 64.0f;
        float gap = 45.0f;
        float totalRowW = pillW * 3.0f + gap * 2.0f;
        float startX = (vWidth - totalRowW) * 0.5f;
        float rowY = 528.0f;

        drawOptionPill(font, virtualMouse, { startX, rowY, pillW, pillH }, "DIFFICULTY", aiLabels[aiOptionIdx], aiOptionIdx, 3);
        drawOptionPill(font, virtualMouse, { startX + pillW + gap, rowY, pillW, pillH }, "MATCH DURATION", durLabels[durationOptionIdx], durationOptionIdx, 3);
        drawOptionPill(font, virtualMouse, { startX + (pillW + gap) * 2.0f, rowY, pillW, pillH }, "EXTRA TIME", extraLabels[extraIdx], extraIdx, 2);
        extraTime = (extraIdx == 1);

        Rectangle backBtn = { startX, 625.0f, 210.0f, 54.0f };
        Rectangle playBtn = { startX + totalRowW - 230.0f, 625.0f, 230.0f, 54.0f };

        bool backHover = CheckCollisionPointRec(virtualMouse, backBtn);
        DrawRectangleRounded(backBtn, 0.3f, 10, backHover ? Fade(BLACK, 0.9f) : Fade(BLACK, 0.75f));
        DrawRectangleRoundedLinesEx(backBtn, 0.3f, 10, 2.0f, backHover ? GOLD : Fade(WHITE, 0.4f));
        Vector2 backTxt = MeasureTextEx(font, "BACK", 26.0f, 2.0f);
        DrawTextEx(font, "BACK", { backBtn.x + (backBtn.width - backTxt.x) * 0.5f, backBtn.y + (backBtn.height - backTxt.y) * 0.5f }, 26.0f, 2.0f, backHover ? GOLD : WHITE);

        bool playHover = CheckCollisionPointRec(virtualMouse, playBtn);
        Color playFill = playHover ? Color{ 165, 32, 130, 255 } : Color{ 125, 20, 98, 255 };
        DrawRectangleRounded(playBtn, 0.3f, 10, playFill);
        DrawRectangleRoundedLinesEx(playBtn, 0.3f, 10, 2.5f, GOLD);
        Vector2 playTxt = MeasureTextEx(font, "PLAY", 28.0f, 2.0f);
        DrawTextEx(font, "PLAY", { playBtn.x + (playBtn.width - playTxt.x) * 0.5f, playBtn.y + (playBtn.height - playTxt.y) * 0.5f }, 28.0f, 2.0f, GOLD);

        if (backHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return SetupAction::Back;
        if ((playHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER)) {
            return SetupAction::StartMatch;
        }

        return SetupAction::None;
    }

    Match buildMatch(const GameAssets& assets, bool isRandom=false) const {
        const auto& codes = assets.getTeamCodes();
        int maxIdx = static_cast<int>(codes.size() - 1);

        int lIdx = leftTeamIdx;
        int rIdx = rightTeamIdx;

        if (isRandom && codes.size() >= 2) {
            lIdx = GetRandomValue(0, maxIdx);
            rIdx = GetRandomValue(0, maxIdx);
            while (rIdx == lIdx) {
                rIdx = GetRandomValue(0, maxIdx);
            }
        }

        Team leftTeam  = !isRandom ? assets.createTeam(codes[lIdx], Side::Left, kFormations[leftFormIdx])
            : assets.createTeam(codes[lIdx], Side::Left);
        Team rightTeam = !isRandom ? assets.createTeam(codes[rIdx], Side::Right, kFormations[rightFormIdx])
            : assets.createTeam(codes[rIdx], Side::Right);

        constexpr std::array<int, 3> kDurations = { 60, 90, 180 };
        PlayerControl rightCtrl = (aiOptionIdx == 4) ? PlayerControl::Human : PlayerControl::AI;

        AiDifficulty diff = AiDifficulty::Hard;
        if (aiOptionIdx == 0) diff = AiDifficulty::Easy;
        else if (aiOptionIdx == 1) diff = AiDifficulty::Medium;
        else if (aiOptionIdx == 2) diff = AiDifficulty::Hard;

        MatchRules rules{
            .allowDraw = !extraTime,
            .realMatchDuration = std::chrono::seconds(kDurations[durationOptionIdx]),
            .extraTimeDuration = std::chrono::seconds(std::max(30, kDurations[durationOptionIdx] / 3)),
            .leftControl = PlayerControl::Human,
            .rightControl = rightCtrl,
            .aiDifficulty = diff
        };

        return Match(std::move(leftTeam), std::move(rightTeam), rules);
    }
};