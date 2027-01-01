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
    bool showKnockoutBracket = false;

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

    void drawNextMatchCard(const GameAssets& assets, const Tournament& tour, Rectangle card) const {
        Font font = assets.getFont();
        DrawRectangleRounded(card, 0.09f, 12, Fade(BLACK, 0.65f));
        DrawRectangleRoundedLinesEx(card, 0.09f, 12, 2.0f, Fade(GOLD, 0.45f));

        const Fixture* next = tour.getNextUserFixture();
        float centerX = card.x + card.width * 0.5f;

        if (!next) {
            const char* msg = tour.isUserEliminated() ? "YOU ARE OUT OF THE TOURNAMENT" : "TOURNAMENT COMPLETED";
            Vector2 mSz = MeasureTextEx(font, msg, 24.0f, 2.0f);
            DrawTextEx(font, msg, { centerX - mSz.x * 0.5f, card.y + card.height * 0.5f - 12.0f }, 24.0f, 2.0f, GOLD);
            return;
        }

        const auto& homeP = assets.getPreset(next->homeCode);
        const auto& awayP = assets.getPreset(next->awayCode);

        drawFlagFit(homeP.flagLeftTex, { card.x + 28.0f, card.y + 14.0f, 125.0f, 82.0f });
        std::string hName = toUpper(homeP.name);
        Vector2 hSz = MeasureTextEx(font, hName.c_str(), 20.0f, 1.5f);
        DrawTextEx(font, hName.c_str(), { card.x + 90.0f - hSz.x * 0.5f, card.y + 112.0f}, 20.0f, 1.5f, WHITE);
        drawStars(card.x + 90.0f, card.y + 142.0f, std::round(homeP.rating / 20.0f));

        Vector2 vsSz = MeasureTextEx(font, "VS", 22.0f, 2.0f);
        DrawTextEx(font, "VS", { centerX - vsSz.x * 0.5f, card.y + 52.0f}, 22.0f, 2.0f, Fade(GOLD, 0.75f));

        drawFlagFit(awayP.flagRightTex, { card.x + card.width - 153.0f, card.y + 14.0f, 125.0f, 82.0f });
        std::string aName = toUpper(awayP.name);
        Vector2 aSz = MeasureTextEx(font, aName.c_str(), 20.0f, 1.5f);
        DrawTextEx(font, aName.c_str(), { card.x + card.width - 90.0f - aSz.x * 0.5f, card.y + 112.0f }, 20.0f, 1.5f, WHITE);
        drawStars(card.x + card.width - 90.0f, card.y + 142.0f, std::round(awayP.rating / 20.0f));

        DrawLineEx( { card.x + 20.0f, card.y + 184.0f}, { card.x + card.width - 20.0f, card.y + 184.0f}, 4.0f, GOLD);

        Rectangle banner = { centerX - 115.0f, card.y + 170.0f, 230.0f, 28.0f };
        DrawRectangleRounded(banner, 0.35f, 8, GOLD);
        Vector2 bSz = MeasureTextEx(font, "NEXT FIXTURE", 16.0f, 1.5f);
        DrawTextEx(font, "NEXT FIXTURE", { centerX - bSz.x * 0.5f, banner.y + 6.0f}, 16.0f, 1.5f, BLACK);

        const char* subLabel;
        switch (tour.getStage()) {
            case TournamentStage::GroupStage:
                subLabel = TextFormat("GROUP %c: MATCH DAY %d", homeP.group, tour.getCurrentMatchday());
                break;
            case TournamentStage::QuarterFinals:
                subLabel = "QUARTERFINAL";
                break;
            case TournamentStage::SemiFinals:
                subLabel = "SEMIFINAL";
                break;
            case TournamentStage::Final:
                subLabel = "FINAL";
                break;
            default:
                subLabel = "NA";
                break;
        }
        Vector2 sSz = MeasureTextEx(font, subLabel, 14.0f, 1.5f);
        DrawTextEx(font, subLabel, { centerX - sSz.x * 0.5f, card.y + 210.0f }, 14.0f, 1.5f, GOLD);
    }

    void drawScheduleCard(const GameAssets& assets, const Tournament& tour, Rectangle card) const {
        Font font = assets.getFont();
        DrawRectangleRounded(card, 0.08f, 12, Fade(BLACK, 0.65f));
        DrawRectangleRoundedLinesEx(card, 0.08f, 12, 2.0f, Fade(GOLD, 0.45f));

        constexpr std::array<char, 4> kGroups = {'A', 'B', 'C', 'D'};
        char currentGroupChar = kGroups[viewedGroupIdx];

        const std::vector<Fixture>* listPtr = &tour.getGroup(currentGroupChar).fixtures;
        const char* header = TextFormat("FIXTURES * GROUP %c", currentGroupChar);

        Vector2 hSz = MeasureTextEx(font, header, 18.0f, 1.5f);
        DrawTextEx(font, header, { card.x + (card.width - hSz.x) * 0.5f, card.y + 12.0f }, 18.0f, 1.5f, GOLD);

        const Fixture* nextUser = tour.getNextUserFixture();

        auto drawFixtureRow = [&](const Fixture& f, float y, float rowH) {
            bool isUserNextMatch = (nextUser && !f.played &&
                                    f.homeCode == nextUser->homeCode &&
                                    f.awayCode == nextUser->awayCode &&
                                    f.matchday == nextUser->matchday);

            Rectangle r = { card.x + 16.0f, y, card.width - 32.0f, rowH};
            DrawRectangleRounded(r, 0.25f, 8, isUserNextMatch ? Fade(GOLD, 0.26f) : Fade(WHITE, 0.05f));
            DrawRectangleRoundedLinesEx(r, 0.25f, 8, isUserNextMatch ? 2.0f : 1.0f, isUserNextMatch ? GOLD : Fade(WHITE, 0.12f));

            const auto& hP = assets.getPreset(f.homeCode);
            const auto& aP = assets.getPreset(f.awayCode);

            drawFlagFit(hP.flagLeftTex, { r.x + 6.0f, r.y + 4.0f, 36.0f, rowH - 8.0f });
            drawFlagFit(aP.flagRightTex, { r.x + r.width - 42.0f, r.y + 4.0f, 36.0f, rowH - 8.0f });

            std::string hName = toUpper(hP.name);
            std::string aName = toUpper(aP.name);
            const char* midTxt = f.played ? TextFormat("%d - %d", f.homeGoals, f.awayGoals) : "VS";
            const char* statusTxt = f.played ? "FULL TIME" : (isUserNextMatch ? "NEXT FIXTURE" : "UPCOMING");

            float centerX = r.x + r.width * 0.5f;
            Vector2 mSz = MeasureTextEx(font, midTxt, 17.0f, 1.5f);
            DrawTextEx(font, midTxt, { centerX - mSz.x * 0.5f, r.y + 4.0f }, 17.0f, 1.5f, f.played ? WHITE : GOLD);

            Vector2 hSz = MeasureTextEx(font, hName.c_str(), 15.0f, 1.0f);
            DrawTextEx(font, hName.c_str(), { centerX - mSz.x * 0.5f - 10.0f - hSz.x, r.y + 5.0f }, 15.0f, 1.0f, WHITE);
            DrawTextEx(font, aName.c_str(), { centerX + mSz.x * 0.5f + 10.0f, r.y + 5.0f }, 15.0f, 1.0f, WHITE);

            Vector2 stSz = MeasureTextEx(font, statusTxt, 11.0f, 1.0f);
            Color stCol = isUserNextMatch ? GOLD : Fade(WHITE, 0.55f);
            DrawTextEx(font, statusTxt, { centerX - stSz.x * 0.5f, r.y + rowH - 14.0f }, 11.0f, 1.0f, stCol);
        };

        if (listPtr) {
            int count = static_cast<int>(listPtr->size());
            float rowH = (count >= 4) ? 40.0f : 52.0f;
            float gap = (count >= 4) ? 4.0 : 10.0f;
            for (int i = 0; i < count; ++i) {
                drawFixtureRow((*listPtr)[i], card.y + 40.0f + i * (rowH + gap), rowH);
            }
        }
    }

    void drawMiniOptionPill(Font font, Vector2 mouse, Rectangle rect, const char* label, const char* value, int& idx, int count) const {
        DrawRectangleRounded(rect, 0.25f, 10, Fade(BLACK, 0.65f));
        DrawRectangleRoundedLinesEx(rect, 0.25f, 10, 1.5f, Fade(GOLD, 0.45f));

        Vector2 lblSz = MeasureTextEx(font, label, 13.0f, 1.5f);
        DrawTextEx(font, label, { rect.x + (rect.width - lblSz.x) * 0.5f, rect.y + 7.0f }, 13.0f, 1.5f, GOLD);

        Rectangle valRow = { rect.x + 8.0f, rect.y + 24.0f, rect.width - 16.0f, 34.0f };
        drawArrowRow(font, mouse, valRow, value, 21.0f);
        int delta = handleArrowRowClick(mouse, valRow);
        if (delta != 0) {
            idx = wrapIndex(idx, delta, count);
        }
    }

    void drawMatchBox(const GameAssets& assets, const Tournament& tour, Rectangle rect,
                  const Fixture* fix, const char* placeholderTop, const char* placeholderBottom, bool isFinal) const {
        Font font = assets.getFont();
        Texture2D matchBg = (isFinal) ? assets.getFinalBg() : assets.getGroupBg();
        const Fixture* nextUser = tour.getNextUserFixture();

        bool isUserNext = (fix && nextUser && !fix->played &&
                           fix->homeCode == nextUser->homeCode &&
                           fix->awayCode == nextUser->awayCode &&
                           fix->matchday == nextUser->matchday);

        if (matchBg.id > 0) {
            DrawTexturePro(matchBg,
                           { 0.0f, 0.0f, static_cast<float>(matchBg.width), static_cast<float>(matchBg.height) },
                           rect, { 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            DrawRectangleRounded(rect, 0.14f, 8, Fade(BLACK, 0.72f));
        }

        float padX = 25.0f;
        float padY = 35.0f;
        float gap = 10.0f;
        float rowH = (rect.height - padY * 2.0f - gap) * 0.5f;

        auto drawTeamLine = [&](float rowY, const std::string& code, const char* fallback, bool isPens, int goals, int pens, bool played, bool won) {
            Rectangle rowRect = { rect.x + padX, rowY, rect.width - padX * 2.0f, rowH };
            Color rowBg = won ? Color{ 50, 74, 53, 210 } : Fade(BLACK, 0.65f);
            Color rowBorder = won ? Color{ 94, 148, 94, 255 } : Fade(GOLD, 0.35f);

            DrawRectangleRounded(rowRect, 0.25f, 8, rowBg);
            DrawRectangleRoundedLinesEx(rowRect, 0.25f, 8, 1.5f, rowBorder);

            if (!code.empty()) {
                const TeamPreset& p = assets.getPreset(code);
                drawFlagFit(p.flagLeftTex, { rowRect.x + 6.0f, rowRect.y + 4.0f, 34.0f, rowRect.height - 8.0f });

                std::string nameUpper = toUpper(p.name);
                DrawTextEx(font, code.c_str(),
                           { rowRect.x + 46.0f, rowRect.y + (rowRect.height - 16.0f) * 0.5f },
                           16.0f, 1.2f, won ? GOLD : WHITE);

                const char* scoreTxt = played ? (!isPens ? TextFormat("%d", goals) : TextFormat("%d (%d)", goals, pens)) : "-";
                Vector2 scSz = MeasureTextEx(font, scoreTxt, 18.0f, 1.0f);
                DrawTextEx(font, scoreTxt,
                           { rowRect.x + rowRect.width - 12.0f - scSz.x, rowRect.y + (rowRect.height - scSz.y) * 0.5f },
                           18.0f, 1.0f, won ? GOLD : Fade(WHITE, 0.85f));
            } else {
                DrawTextEx(font, fallback,
                           { rowRect.x + 12.0f, rowRect.y + (rowRect.height - 14.0f) * 0.5f },
                           14.0f, 1.0f, Fade(WHITE, 0.45f));
            }
        };

        float topY = rect.y + padY - 5.0f;
        float botY = topY + rowH + gap;

        if (fix) {
            bool homeWon = fix->played && (fix->homeGoals > fix->awayGoals ||
                           (fix->homeGoals == fix->awayGoals && fix->decidedByPenalties && fix->homePenalties > fix->awayPenalties));
            bool awayWon = fix->played && (fix->awayGoals > fix->homeGoals ||
                           (fix->homeGoals == fix->awayGoals && fix->decidedByPenalties && fix->awayPenalties > fix->homePenalties));
            drawTeamLine(topY, fix->homeCode, placeholderTop, fix->decidedByPenalties, fix->homeGoals, fix->homePenalties, fix->played, homeWon);
            drawTeamLine(botY, fix->awayCode, placeholderBottom, fix->decidedByPenalties, fix->awayGoals, fix->awayPenalties, fix->played, awayWon);
        } else {
            drawTeamLine(topY, "", placeholderTop, false, 0, 0, false, false);
            drawTeamLine(botY, "", placeholderBottom, false, 0, 0, false, false);
        }

        const char* status = isUserNext ? "YOUR MATCH" : (fix && fix->played ? "FULL TIME" : "UPCOMING");
        Vector2 stSz = MeasureTextEx(font, status, 15.0f, 1.0f);
        DrawTextEx(font, status,
                   { rect.x + (rect.width - stSz.x) * 0.5f, rect.y + rect.height - stSz.y - 15.0f },
                   15.0f, 1.0f, isUserNext ? GOLD : WHITE);
    }

    void drawBracketView(const GameAssets& assets, const Tournament& tour, int vWidth) const {
        Font font = assets.getFont();
        float centerX = vWidth * 0.5f;

        DrawTextEx(font, "QUARTERFINALS", { 75.0f, 162.0f }, 16.0f, 1.5f, GOLD);
        DrawTextEx(font, "SEMIFINAL 1",   { 340.0f, 258.0f }, 16.0f, 1.5f, GOLD);
        DrawTextEx(font, "FINAL",         { centerX - 28.0f, 245.0f }, 18.0f, 1.5f, GOLD);
        DrawTextEx(font, "SEMIFINAL 2",   { 835.0f, 258.0f }, 16.0f, 1.5f, GOLD);
        DrawTextEx(font, "QUARTERFINALS", { 1070.0f, 162.0f }, 16.0f, 1.5f, GOLD);

        const auto& qfs = tour.getQuarterFinals();
        const auto& sfs = tour.getSemiFinals();
        const Fixture* fin = (tour.getFinalMatch().homeCode.empty()) ? nullptr : &tour.getFinalMatch();

        auto getPtr = [](const std::vector<Fixture>& v, size_t idx) -> const Fixture* {
            return (idx < v.size()) ? &v[idx] : nullptr;
        };

        Rectangle qf1 = {35.0f, 190.0f, 215.0f, 165.0f};
        Rectangle qf3 = {35.0f, 420.0f, 215.0f, 165.0f};
        Rectangle sf1 = {centerX - 370.0f, 307.5f, 215.0f, 165.0f};

        Rectangle fnl = { centerX - 130.0f, 305.0f, 260.0f, 165.0f };

        Rectangle sf2 = {centerX + 155.0f, 307.5f, 215.0f, 165.0f};
        Rectangle qf2 = {1030.0f, 190.0f, 215.0f, 165.0f};
        Rectangle qf4 = {1030.0f, 420.0f, 215.0f, 165.0f};

        Color qfCol = (tour.getStage() > TournamentStage::QuarterFinals) ? Fade(GOLD, 0.85f) : Fade(GOLD, 0.55f);
        Color sfCol = (tour.getStage() > TournamentStage::Final) ? Fade(GOLD, 0.85f) : Fade(GOLD, 0.55f);

        // Lewa strona (QF1 + QF2 -> SF1 -> FINAL)
        DrawLineEx({ 245.0f, 272.0f }, { 265.0f, 272.0f }, 2.0f, qfCol);
        DrawLineEx({ 245.0f, 505.0f }, { 265.0f, 505.0f }, 2.0f, qfCol);
        DrawLineEx({ 265.0f, 272.0f }, { 265.0f, 505.0f }, 2.0f, qfCol);
        DrawLineEx({ 265.0f, 388.0f }, { 285.0f, 388.0f }, 2.0f, qfCol);
        DrawLineEx({ 490.0f, 388.0f }, { fnl.x, 388.0f },  2.0f, sfCol);

        // Prawa strona (QF3 + QF4 -> SF2 -> FINAL)
        DrawLineEx({ 1040.0f, 272.0f }, { 1022.0f, 272.0f }, 2.0f, qfCol);
        DrawLineEx({ 1040.0f, 505.0f }, { 1022.0f, 505.0f }, 2.0f, qfCol);
        DrawLineEx({ 1022.0f, 272.0f }, { 1022.0f, 505.0f }, 2.0f, qfCol);
        DrawLineEx({ 1022.0f, 388.0f }, {  995.0f, 388.0f }, 2.0f, qfCol);
        DrawLineEx({  770.0f, 388.0f }, { fnl.x + fnl.width + 30.0f, 388.0f }, 2.0f, sfCol);

        drawMatchBox(assets, tour, qf1, getPtr(qfs, 0), "WINNER A", "RUNNER-UP B", false);
        drawMatchBox(assets, tour, qf3, getPtr(qfs, 2), "WINNER C", "RUNNER-UP D", false);
        drawMatchBox(assets, tour, qf2, getPtr(qfs, 1), "WINNER B", "RUNNER-UP A", false);
        drawMatchBox(assets, tour, qf4, getPtr(qfs, 3), "WINNER D", "RUNNER-UP C", false);

        drawMatchBox(assets, tour, sf1, getPtr(sfs, 0), "WINNER QF1", "WINNER QF2", false);
        drawMatchBox(assets, tour, sf2, getPtr(sfs, 1), "WINNER QF3", "WINNER QF4", false);
        drawMatchBox(assets, tour, fnl, fin,            "WINNER SF1", "WINNER SF2", true);

        Texture2D trophy = assets.getTrophy();
        DrawTexturePro(trophy,
            {0.0f, 0.0f, static_cast<float>(trophy.width), static_cast<float>(trophy.height)},
            {centerX - 80.0f, 105.0f, 160.0f, 160.0f},
            {0.0f, 0.0f,}, 0.0f, WHITE);
    }

public:
    void syncToUserGroup(const GameAssets& assets, const Tournament& tour) {
        char g = assets.getPreset(tour.getUserTeamCode()).group;
        if (g >= 'A' && g <= 'D') {
            viewedGroupIdx = g - 'A';
        }
        showKnockoutBracket = (tour.getStage() != TournamentStage::GroupStage);
    }

    HubAction updateAndDraw(const GameAssets& assets, const Tournament& tour, Vector2 virtualMouse, int vWidth = 1280, int vHeight = 720) {
        float centerX = static_cast<float>(vWidth / 2.0f);
        Rectangle playBtn;
        Rectangle formationRect;
        Rectangle timeRect;

        Font font = assets.getFont();
        Texture2D menuBg = assets.getMenuBg();
        DrawTexturePro(menuBg,
            { 0.0f, 0.0f, static_cast<float>(menuBg.width), static_cast<float>(menuBg.height) },
            { 0.0f, 0.0f, static_cast<float>(vWidth), static_cast<float>(vHeight)},
            { 0.0f, 0.0f }, 0.0f, WHITE);

        const auto& userPreset = assets.getPreset(tour.getUserTeamCode());
        drawFlagFit(userPreset.flagLeftTex, { 80.0f, 32.0f, 92.0f, 62.0f });
        DrawTextEx(font, "YOUR TEAM:", { 185.0f, 44.0f}, 18.0f, 1.5f, GOLD);
        std::string userUpper = toUpper(userPreset.name);
        DrawTextEx(font, userUpper.c_str(), {185.0f, 68.0f}, 24.0f, 1.5f, WHITE);

        Texture2D logo = assets.getEuroLogo();
        DrawTexturePro(logo,
            { 0.0f, 0.0f, static_cast<float>(logo.width), static_cast<float>(logo.height) },
            { centerX - 40.0f, 10.0f, 80.0f, 80.0f },
            {0.0f, 0.0f}, 0.0f, WHITE);

        const char* stageTxt = getStageLabel(tour.getStage());
        Vector2 stSz = MeasureTextEx(font, stageTxt, 18.0f, 1.5f);
        DrawTextEx(font, stageTxt, { (vWidth - stSz.x) * 0.5f, 92.0f }, 18.0f, 1.5f, WHITE);

        if (!showKnockoutBracket) {
            Rectangle mainPanel = { 55.0f, 110.0f, 700.0f, 405.0f };
            drawGroupTablePanel(assets, tour, virtualMouse, mainPanel);

            Rectangle card = { 800.0f, 110.0f, 400.0f, 230.0f };
            drawNextMatchCard(assets, tour, card);

            Rectangle scheduleCard = { 800.0f, 360.0f, 400.0f, 320.0f};
            drawScheduleCard(assets, tour, scheduleCard);

            playBtn = { 535.0f, 614.0f, 200.0f, 66.0f };
            formationRect = { 75.0f, 530.0f, 320.0f, 68.0f };
            timeRect = { 415.0f, 530.0f, 320.0f, 68.0f };
        } else {
            drawBracketView(assets, tour, vWidth);
            playBtn = { 1000.0f ,614.f ,200.0f, 66.0f};
            formationRect = { 300.0f, 613.0f, 320.0f, 68.0f };
            timeRect = { 660.0f, 613.0f, 320.0f, 68.0f };
        }
        const char* durLabels[] = { "1 MIN", "1.5 MIN", "3 MIN" };
        drawMiniOptionPill(font, virtualMouse, formationRect, "FORMATION", formationToString(kFormations[formIdx]), formIdx, 4);
        drawMiniOptionPill(font, virtualMouse, timeRect, "TIME", durLabels[durationOptionIdx], durationOptionIdx, 3);

        Rectangle backBtn = { 75.0f, 614.0f, 200.0f, 66.0f };

        bool backHover = CheckCollisionPointRec(virtualMouse, backBtn);
        DrawRectangleRounded(backBtn, 0.25f, 10, backHover ? Fade(BLACK, 0.9f) : Fade(BLACK, 0.75f));
        DrawRectangleRoundedLinesEx(backBtn, 0.25f, 10, 2.0f, backHover ? GOLD : Fade(WHITE, 0.4f));
        Vector2 backTxt = MeasureTextEx(font, "BACK", 26.0f, 2.0f);
        DrawTextEx(font, "BACK", { backBtn.x + (backBtn.width - backTxt.x) * 0.5f, backBtn.y + (backBtn.height - backTxt.y) * 0.5f }, 26.0f, 2.0f, backHover ? GOLD : WHITE);

        const Fixture* next = tour.getNextUserFixture();
        bool canPlay = (next != nullptr);
        bool canSimRest = (!canPlay && tour.getStage() != TournamentStage::Completed);

        const char* actionLabel = canPlay ? "PLAY" : (canSimRest ? "SIMULATE REST" : "NEW TOURNAMENT");
        bool playHover = CheckCollisionPointRec(virtualMouse, playBtn);
        Color playFill = playHover ? Color{ 165, 32, 130, 255 } : Color{ 125, 20, 98, 255 };
        DrawRectangleRounded(playBtn, 0.25f, 10, playFill);
        DrawRectangleRoundedLinesEx(playBtn, 0.25f, 10, 2.5f, GOLD);
        Vector2 playTxt = MeasureTextEx(font, actionLabel, 24.0f, 2.0f);
        DrawTextEx(font, actionLabel, { playBtn.x + (playBtn.width - playTxt.x) * 0.5f, playBtn.y + (playBtn.height - playTxt.y) * 0.5f }, 24.0f, 2.0f, GOLD);

        Rectangle toggleBtn = { 1015.0f, 32.0f, 210.0f, 44.0f };
        const char* toggleLabel = showKnockoutBracket ? "VIEW GROUPS" : "VIEW BRACKET";
        bool toggleHover = CheckCollisionPointRec(virtualMouse, toggleBtn);

        DrawRectangleRounded(toggleBtn, 0.3f, 8, toggleHover ? Fade(GOLD, 0.25f) : Fade(BLACK, 0.65f));
        DrawRectangleRoundedLinesEx(toggleBtn, 0.3f, 8, 1.5f, toggleHover ? GOLD : Fade(WHITE, 0.45f));

        Vector2 tSz = MeasureTextEx(font, toggleLabel, 18.0f, 1.5f);
        DrawTextEx(font, toggleLabel,
                   { toggleBtn.x + (toggleBtn.width - tSz.x) * 0.5f,
                     toggleBtn.y + (toggleBtn.height - tSz.y) * 0.5f },
                   18.0f, 1.5f, toggleHover ? GOLD : WHITE);

        if (toggleHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            showKnockoutBracket = !showKnockoutBracket;
        }

        if (backHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return HubAction::BackToMenu;
        if ((playHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER)) {
            if (canPlay) return HubAction::PlayNextMatch;
            if (canSimRest) return HubAction::SimulateRest;
            return HubAction::BackToMenu;
        }

        return HubAction::None;
    }

    Formation getSelectedFormation() const { return kFormations[formIdx]; }

    int getSelectedDurationSeconds() const {
        constexpr std::array<int, 3> kDurations = { 60, 90, 180 };
        return kDurations[durationOptionIdx];
    }
};