#pragma once
#include "raylib.h"
#include "Match.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

class MatchRenderer {
private:
    Texture2D stadiumTex;
    Texture2D pitchTex;
    Texture2D goalTex;
    Texture2D scoreBoardTex;
    Font font;

    int virtualWidth;
    int virtualHeight;
    float introSlideProgress = 0.0f;
    float goalAnimTimer = 0.0f;

    static float easeOutCubic(float t) {
        return 1.0f - std::pow(1.0f - std::clamp(t, 0.0f, 1.0f), 3.0f);
    }

    void drawScoreboard(const Match& match, float centerX) const {
        float eased = easeOutCubic(introSlideProgress);
        float targetY = 18.0f;
        float startY = -80.0f;
        float currentY = startY + (targetY - startY) * eased;

        float boardWidth = 440.0f;
        float boardHeight = 56.0f;
        float boardX = 120.0f;

        Rectangle src = { 0.0f, 0.0f, (float)scoreBoardTex.width, (float)scoreBoardTex.height };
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
public:
    MatchRenderer(Texture2D stadium, Texture2D pitch, Texture2D goal, Texture2D scoreBoard, Font euroFont, int vWidth = 1280, int vHeight = 720)
        : stadiumTex(stadium), pitchTex(pitch), goalTex(goal), scoreBoardTex(scoreBoard), font(euroFont),
          virtualWidth(vWidth), virtualHeight(vHeight) {}

    void reset() {
        introSlideProgress = 0.0f;
        goalAnimTimer = 0.0f;
    }

    void update(float dt, const Match& match) {
        if (introSlideProgress < 1.0f) {
            introSlideProgress = std::min(1.0f, introSlideProgress + dt * 1.1f);
        }

        if (match.getPhase() == MatchPhase::GoalCelebration) {
            goalAnimTimer += dt;
        } else {
            goalAnimTimer = 0.0f;
        }
    }

    void draw(const Match& match) const {
        const auto& pitch = match.getPitch();
        Rectangle bounds = pitch.getBounds();
        float centerX = bounds.x + bounds.width * 0.5f;

        DrawTexturePro(stadiumTex,
                       { 0.0f, 0.0f, (float)stadiumTex.width, (float)stadiumTex.height },
                       { 0.0f, 0.0f, (float)virtualWidth, (float)virtualHeight },
                       { 0.0f, 0.0f }, 0.0f, WHITE);

        DrawTexturePro(pitchTex,
                       { 0.0f, 0.0f, (float)pitchTex.width, (float)pitchTex.height },
                       bounds, { 0.0f, 0.0f }, 0.0f, WHITE);

        match.getAim().draw();

        Vector2 bPos = match.getBall().getPosition();
        float bR = match.getBall().getRadius();
        DrawCircleV({ bPos.x + 3.0f, bPos.y + 4.0f }, bR, Fade(BLACK, 0.35f));
        DrawCircleV(bPos, bR, WHITE);
        DrawCircleLinesV(bPos, bR, BLACK);

        match.getLeftTeam().drawPucks();
        match.getRightTeam().drawPucks();

        const auto& posts = pitch.getGoalPosts();
        float goalDepth = 50.0f;

        float leftGoalHeight = posts[1].y - posts[0].y + 20.0f;
        Rectangle leftSrc = { 0.0f, 0.0f, (float)goalTex.width, (float)goalTex.height };
        Rectangle leftDst = { posts[0].x - goalDepth + 5.0f, posts[0].y - 20.0f, goalDepth, leftGoalHeight };
        DrawTexturePro(goalTex, leftSrc, leftDst, { 0.0f, 0.0f }, 0.0f, WHITE);

        float rightGoalHeight = posts[3].y - posts[2].y + 20.0f;
        Rectangle rightSrc = { 0.0f, 0.0f, -(float)goalTex.width, (float)goalTex.height };
        Rectangle rightDst = { posts[2].x - 5.0f, posts[2].y - 20.0f, goalDepth, rightGoalHeight };
        DrawTexturePro(goalTex, rightSrc, rightDst, { 0.0f, 0.0f }, 0.0f, WHITE);

        drawScoreboard(match, centerX);
        // drawGoalBanner(match, centerX);
        // drawEndOverlay(match, centerX);
    }
};