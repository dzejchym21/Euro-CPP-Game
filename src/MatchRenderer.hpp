#pragma once
#include "raylib.h"
#include "Match.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <string>

struct ScoreboardTextures {
    Texture2D matchHud{};
    Texture2D goalBanner1{};
    Texture2D goalBanner2{};
    Texture2D endOverlay{};
};

class MatchRenderer {
private:
    Texture2D stadiumTex;
    Texture2D pitchTex;
    Texture2D goalTex;
    Texture2D ballTex;
    Texture2D scoreBoardTex;
    Texture2D goalBannerTex1;
    Texture2D goalBannerTex2;
    Texture2D endOverlayTex;
    Font font;

    int virtualWidth;
    int virtualHeight;
    float introSlideProgress = 0.0f;
    float goalAnimTimer = 0.0f;

    static float easeOutCubic(float t) {
        return 1.0f - std::pow(1.0f - std::clamp(t, 0.0f, 1.0f), 3.0f);
    }

    static std::string toUpper(std::string s) {
        for (char& c : s) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return s;
    }

    void drawScoreboard(const Match& match) const {
        float eased = easeOutCubic(introSlideProgress);
        if (eased <= 0.01f) return;

        float targetY = 18.0f;
        float startY = -80.0f;
        float currentY = startY + (targetY - startY) * eased;

        float boardWidth = 440.0f;
        float boardHeight = 56.0f;
        float boardX = 120.0f;

        Rectangle src = { 0.0f, 0.0f, static_cast<float>(scoreBoardTex.width), static_cast<float>(scoreBoardTex.height) };
        Rectangle dst = { boardX, currentY, boardWidth, boardHeight };
        DrawTexturePro(scoreBoardTex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);

        int totalSec = match.getDisplayMatchSeconds();
        int minutes = totalSec / 60;
        int seconds = totalSec % 60;

        DrawTextEx(font, TextFormat("%02d:%02d", minutes, seconds),
                   { boardX + 45.0f, currentY + 12.0f }, 40, 2.0f, WHITE);

        const char* scoreText = TextFormat("%s %d : %d %s",
                                           match.getLeftTeam().getShortName().c_str(),
                                           match.getScoreLeft(),
                                           match.getScoreRight(),
                                           match.getRightTeam().getShortName().c_str());
        DrawTextEx(font, scoreText, { boardX + 195.0f, currentY + 12.0f }, 40, 2.0f, WHITE);

        if (match.getPhase() == MatchPhase::RegularTime || match.getPhase() == MatchPhase::ExtraTime) {
            float indicatorX = (match.getCurrentTurn() == Side::Left) ? (boardX + 215.0f) : (boardX + 390.0f);
            DrawRectangleRounded({ indicatorX, currentY + 56.0f, 44.0f, 4.0f }, 0.5f, 4, GOLD);
        }
    }

    void drawGoalBanner(const Match& match) const {
        if (match.getPhase() != MatchPhase::GoalCelebration) return;

        float tPurple = easeOutCubic(goalAnimTimer / 0.35f);
        float tBlack = easeOutCubic((goalAnimTimer - 0.18f) / 0.37f);

        float exitAlpha = 1.0f;
        float exitSlideY = 0.0f;
        if (goalAnimTimer > 2.10f) {
            float tOut = std::clamp((2.50f - goalAnimTimer) / 0.40f, 0.0f, 1.0f);
            exitAlpha = tOut;
            exitSlideY = (1.0f - tOut) * 28.0f;
        }

        const Team& scoringTeam = (match.getLastScorer() == Side::Left)
            ? match.getLeftTeam()
            : match.getRightTeam();

        float centerX = virtualWidth * 0.5f;
        float baseTargetY = virtualHeight - 245.0f;

        float purpleW = 800.0f;
        float purpleH = 78.0f;
        float blackW = 640.0f;
        float blackH = 60.0f;

        float purpleX = centerX - purpleW * 0.5f;
        float purpleY = baseTargetY + (1.0f - tPurple) * 45.0f + exitSlideY;
        float purpleAlpha = tPurple * exitAlpha;

        float blackX = centerX - blackW * 0.5f + 10.0f;
        float blackHiddenY = purpleY + purpleH - blackH - 4.0f;
        float blackTargetY = purpleY + purpleH - 20.0f;
        float blackY = blackHiddenY + (blackTargetY - blackHiddenY) * tBlack;
        float blackAlpha = tBlack * exitAlpha;

        if (tBlack > 0.01f) {
            Rectangle bSrc = { 0.0f, 0.0f, static_cast<float>(goalBannerTex2.width), static_cast<float>(goalBannerTex2.height) };
            Rectangle bDst = { blackX, blackY, blackW, blackH };
            DrawTexturePro(goalBannerTex2, bSrc, bDst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, blackAlpha));

            const char* goalText = TextFormat("%d'  GOAL!", match.getLastGoalMinute());
            float fontSizeBlack = 28.0f;
            Vector2 textSize = MeasureTextEx(font, goalText, fontSizeBlack, 2.0f);
            DrawTextEx(font, goalText,
                       { centerX - textSize.x * 0.5f, blackY + (blackH - textSize.y) * 0.5f + 2.0f },
                       fontSizeBlack, 2.0f, Fade(WHITE, blackAlpha));
        }

        if (tPurple > 0.01f) {
            Rectangle pSrc = { 0.0f, 0.0f, static_cast<float>(goalBannerTex1.width), static_cast<float>(goalBannerTex1.height) };
            Rectangle pDst = { purpleX, purpleY, purpleW, purpleH };
            DrawTexturePro(goalBannerTex1, pSrc, pDst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, purpleAlpha));

            Texture2D flag = scoringTeam.getFlagTexture();
            float flagSize = 70.0f;
            float flagX = purpleX + 80.0f;
            float flagY = purpleY + 14.0f + (purpleH - 14.0f - flagSize) * 0.5f;

            if (flag.id > 0) {
                Rectangle fSrc = { 0.0f, 0.0f, static_cast<float>(flag.width), static_cast<float>(flag.height) };
                Rectangle fDst = { flagX, flagY, flagSize, flagSize };
                DrawTexturePro(flag, fSrc, fDst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, purpleAlpha));
            }

            std::string teamNameUpper = toUpper(scoringTeam.getName());
            float fontSizePurple = 34.0f;
            Vector2 nameSize = MeasureTextEx(font, teamNameUpper.c_str(), fontSizePurple, 2.0f);
            float nameX = centerX - nameSize.x * 0.5f;
            float nameY = purpleY + 14.0f + (purpleH - 14.0f - nameSize.y) * 0.5f;

            DrawTextEx(font, teamNameUpper.c_str(), { nameX, nameY }, fontSizePurple, 2.0f, Fade(WHITE, purpleAlpha));
        }
    }

public:
    MatchRenderer(Texture2D stadium, Texture2D pitch, Texture2D ball, Texture2D goal, ScoreboardTextures sc, Font euroFont, int vWidth = 1280, int vHeight = 720)
        : stadiumTex(stadium), pitchTex(pitch), ballTex(ball), goalTex(goal), font(euroFont),
          virtualWidth(vWidth), virtualHeight(vHeight) {
        scoreBoardTex = sc.matchHud;
        goalBannerTex1 = sc.goalBanner1;
        goalBannerTex2 = sc.goalBanner2;
        endOverlayTex = sc.endOverlay;
    }

    void reset() {
        introSlideProgress = 0.0f;
        goalAnimTimer = 0.0f;
    }

    void update(float dt, const Match& match) {
        if (match.getPhase() == MatchPhase::GoalCelebration) {
            introSlideProgress = std::max(0.0f, introSlideProgress - dt * 3.5f);
            goalAnimTimer += dt;
        } else {
            introSlideProgress = std::min(1.0f, introSlideProgress + dt * 1.6f);
            goalAnimTimer = 0.0f;
        }
    }

    void draw(const Match& match) const {
        const auto& pitch = match.getPitch();
        Rectangle bounds = pitch.getBounds();

        DrawTexturePro(stadiumTex,
                       { 0.0f, 0.0f, static_cast<float>(stadiumTex.width), static_cast<float>(stadiumTex.height) },
                       { 0.0f, 0.0f, static_cast<float>(virtualWidth), static_cast<float>(virtualHeight) },
                       { 0.0f, 0.0f }, 0.0f, WHITE);

        DrawTexturePro(pitchTex,
                       { 0.0f, 0.0f, static_cast<float>(pitchTex.width), static_cast<float>(pitchTex.height) },
                       bounds, { 0.0f, 0.0f }, 0.0f, WHITE);

        match.getAim().draw();

        Vector2 bPos = match.getBall().getPosition();
        float bR = match.getBall().getRadius();

        DrawCircleV({ bPos.x + 3.0f, bPos.y + 4.0f }, bR, Fade(BLACK, 0.35f));
        Rectangle ballSrc = { 0.0f, 0.0f, static_cast<float>(ballTex.width), static_cast<float>(ballTex.height) };
        Rectangle ballDst = { bPos.x, bPos.y, bR * 2.0f, bR * 2.0f };
        Vector2 ballOrigin = { bR, bR };
        DrawTexturePro(ballTex, ballSrc, ballDst, ballOrigin, 0.0f, WHITE);

        match.getLeftTeam().drawPucks();
        match.getRightTeam().drawPucks();

        const auto& posts = pitch.getGoalPosts();
        float goalDepth = 50.0f;

        float leftGoalHeight = posts[1].y - posts[0].y + 20.0f;
        Rectangle leftSrc = { 0.0f, 0.0f, static_cast<float>(goalTex.width), static_cast<float>(goalTex.height) };
        Rectangle leftDst = { posts[0].x - goalDepth + 5.0f, posts[0].y - 20.0f, goalDepth, leftGoalHeight };
        DrawTexturePro(goalTex, leftSrc, leftDst, { 0.0f, 0.0f }, 0.0f, WHITE);

        float rightGoalHeight = posts[3].y - posts[2].y + 20.0f;
        Rectangle rightSrc = { 0.0f, 0.0f, -static_cast<float>(goalTex.width), static_cast<float>(goalTex.height) };
        Rectangle rightDst = { posts[2].x - 5.0f, posts[2].y - 20.0f, goalDepth, rightGoalHeight };
        DrawTexturePro(goalTex, rightSrc, rightDst, { 0.0f, 0.0f }, 0.0f, WHITE);

        drawScoreboard(match);
        drawGoalBanner(match);
    }
};