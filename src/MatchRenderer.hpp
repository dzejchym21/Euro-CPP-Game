#pragma once
#include "raylib.h"
#include "Match.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <string>

struct ScoreboardTextures {
    Texture2D introCard{};
    Texture2D matchHud{};
    Texture2D goalBanner1{};
    Texture2D goalBanner2{};
    Texture2D endOverlay{};
};

struct Audio {
    Sound crowd{};
    Sound goal{};
    Sound drums{};
    Sound whistle{};
    Sound endWhistle{};
    Sound intro{};
    // Sound miss{};
    // Sound kick{};
};

class MatchRenderer {
private:
    Texture2D stadiumTex;
    Texture2D pitchTex;
    Texture2D goalTex;
    Texture2D ballTex;
    Texture2D introCardTex;
    Texture2D scoreBoardTex;
    Texture2D goalBannerTex1;
    Texture2D goalBannerTex2;
    Texture2D endOverlayTex;
    Font font;

    Audio sounds;

    MatchPhase prevPhase = MatchPhase::Intro;
    float drumTimer = 10.0f;
    float introMusicVol = 0.0f;
    float crowdVol = 1.0f;

    int virtualWidth;
    int virtualHeight;
    float introSlideProgress = 0.0f;
    float introAnimTimer = 0.0f;
    float goalAnimTimer = 0.0f;
    float endAnimTimer = 0.0f;

    static float easeOutCubic(float t) {
        return 1.0f - std::pow(1.0f - std::clamp(t, 0.0f, 1.0f), 3.0f);
    }

    static std::string toUpper(std::string s) {
        for (char& c : s) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return s;
    }

    static std::string buildGoalString(const Match& match, Side side) {
        std::string result;
        for (const auto& goal : match.getGoalEvents()) {
            if (goal.scorer == side) {
                result += std::to_string(goal.minute) + "' ";
            }
        }
        return result;
    }

    void drawIntro(const Match& match) const {
        if (match.getPhase() != MatchPhase::Intro) return;

        const float startDelay = 0.50f;
        const float totalDuration = 6.0f;

        float centerX = virtualWidth * 0.5f;
        float centerY = virtualHeight * 0.5f;

        float exitAlpha = 1.0f;
        if (introAnimTimer > totalDuration - 0.55f) {
            exitAlpha = std::clamp((totalDuration - introAnimTimer) / 0.55f, 0.0f, 1.0f);
        }

        float t = introAnimTimer - startDelay;
        if (t < 0.0f) return;

        float bgFade = std::clamp(t / 0.25f, 0.0f, 1.0f);
        DrawRectangle(0, 0, virtualWidth, virtualHeight, Fade(BLACK, 0.55f * bgFade * exitAlpha));

        float cardH = virtualHeight * 0.90f;
        float cardW = (introCardTex.height > 0)
            ? cardH * (static_cast<float>(introCardTex.width) / static_cast<float>(introCardTex.height))
            : 710.0f;
        float cardX = centerX - cardW * 0.5f;
        float cardY = centerY - cardH * 0.5f;

        float pCard = std::clamp(t / 0.45f, 0.0f, 1.0f);
        float cardSmooth = easeOutCubic(pCard);

        if (introCardTex.id > 0 && cardSmooth > 0.01f) {
            float curW = cardW * cardSmooth;
            float curH = cardH * (0.35f + 0.65f * cardSmooth);

            Rectangle src = { 0.0f, 0.0f, static_cast<float>(introCardTex.width), static_cast<float>(introCardTex.height) };
            Rectangle dst = { centerX - curW * 0.5f, centerY - curH * 0.5f, curW, curH };
            DrawTexturePro(introCardTex, src, dst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, exitAlpha));
        }

        if (t < 0.35f) {
            float flashProgress = t / 0.35f;
            float flashRadius = 30.0f + flashProgress * 360.0f;
            unsigned char flashAlpha = static_cast<unsigned char>(235.0f * (1.0f - flashProgress));

            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient(static_cast<int>(centerX),
                               static_cast<int>(centerY),
                               flashRadius,
                               Color{ 255, 235, 160, flashAlpha },
                               Color{ 255, 180, 60, 0 });
            EndBlendMode();
        }

        if (t > 0.30f) {
            float flagTime = t - 0.30f;
            float pFlag = std::clamp(flagTime / 0.30f, 0.0f, 1.0f);
            float popScale = easeOutCubic(pFlag);

            float swingAngle = 25.0f * std::exp(-4.0f * flagTime) * std::sin(15.0f * flagTime);
            float windAngle  = 1.8f * std::sin(static_cast<float>(GetTime()) * 2.5f);

            float flagScale = 0.085f;

            Texture2D leftFlag = match.getLeftTeam().getFlagTexture();
            if (leftFlag.id > 0) {
                float fW = leftFlag.width * flagScale;
                float fH = leftFlag.height * flagScale;
                float targetLX = cardX + cardW * 0.24f;
                float targetLY = cardY + cardH * 0.32f;

                float curLX = centerX + (targetLX - centerX) * popScale;
                float curLY = centerY + (targetLY - centerY) * popScale;

                Rectangle srcL = { 0.0f, 0.0f, static_cast<float>(leftFlag.width), static_cast<float>(leftFlag.height) };
                Rectangle dstL = { curLX, curLY, fW * popScale, fH * popScale };
                Vector2 originL = { (fW * 0.5f) * popScale, (fH * 0.5f) * popScale };
                DrawTexturePro(leftFlag, srcL, dstL, originL, -swingAngle + windAngle, Fade(WHITE, exitAlpha));
            }

            Texture2D rightFlag = match.getRightTeam().getRightFlagTexture();
            if (rightFlag.id > 0) {
                float fW = rightFlag.width * flagScale;
                float fH = rightFlag.height * flagScale;
                float targetRX = cardX + cardW * 0.76f;
                float targetRY = cardY + cardH * 0.68f;

                float curRX = centerX + (targetRX - centerX) * popScale;
                float curRY = centerY + (targetRY - centerY) * popScale;

                Rectangle srcR = { 0.0f, 0.0f, static_cast<float>(rightFlag.width), static_cast<float>(rightFlag.height) };
                Rectangle dstR = { curRX, curRY, fW * popScale, fH * popScale };
                Vector2 originR = { (fW * 0.5f) * popScale, (fH * 0.5f) * popScale };
                DrawTexturePro(rightFlag, srcR, dstR, originR, swingAngle + windAngle, Fade(WHITE, exitAlpha));
            }
        }

        if (t > 0.60f) {
            float textAlpha = std::clamp((t - 0.60f) / 0.35f, 0.0f, 1.0f) * exitAlpha;

            Color whiteCol  = Fade(WHITE, textAlpha);
            Color yellowCol = Fade(Color{ 255, 220, 40, 255 }, textAlpha);
            Color shadowCol = Fade(BLACK, textAlpha * 0.75f);
            float spacing = 2.5f;

            const char* stageText = match.getMatchType();
            float stageSize = 36.0f;
            Vector2 stageSz = MeasureTextEx(font, stageText, stageSize, spacing);
            float stageX = centerX - stageSz.x * 0.5f;
            float stageY = cardY + 34.0f;
            DrawTextEx(font, stageText, { stageX + 2.0f, stageY + 2.0f }, stageSize, spacing, shadowCol);
            DrawTextEx(font, stageText, { stageX, stageY }, stageSize, spacing, whiteCol);

            std::string leftName = toUpper(match.getLeftTeam().getName());
            float nameSize = 44.0f;
            float leftTextX = centerX - 10.0f;
            float leftTextY = cardY + cardH * 0.28f;
            DrawTextEx(font, leftName.c_str(), { leftTextX + 2.0f, leftTextY + 2.0f }, nameSize, spacing, shadowCol);
            DrawTextEx(font, leftName.c_str(), { leftTextX, leftTextY }, nameSize, spacing, whiteCol);

            const char* vsText = "VS";
            float vsSize = 38.0f;
            Vector2 vsSz = MeasureTextEx(font, vsText, vsSize, spacing);
            float vsX = centerX - vsSz.x * 0.5f;
            float vsY = centerY - vsSz.y * 0.5f;
            DrawTextEx(font, vsText, { vsX + 2.0f, vsY + 2.0f }, vsSize, spacing, shadowCol);
            DrawTextEx(font, vsText, { vsX, vsY }, vsSize, spacing, yellowCol);

            std::string rightName = toUpper(match.getRightTeam().getName());
            Vector2 rSz = MeasureTextEx(font, rightName.c_str(), nameSize, spacing);
            float rightTextX = centerX + 10.0f - rSz.x;
            float rightTextY = cardY + cardH * 0.64f;
            DrawTextEx(font, rightName.c_str(), { rightTextX + 2.0f, rightTextY + 2.0f }, nameSize, spacing, shadowCol);
            DrawTextEx(font, rightName.c_str(), { rightTextX, rightTextY }, nameSize, spacing, whiteCol);
        }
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
            float fontSizeBlack = 26.0f;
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
            const float flagScale = 0.035f;
            float flagW = flag.width * flagScale;
            float flagH = flag.height * flagScale;
            float flagX = purpleX + 80.0f;
            float flagY = purpleY + 14.0f + (purpleH - 14.0f - flagH) * 0.5f;

            if (flag.id > 0) {
                Rectangle fSrc = { 0.0f, 0.0f, static_cast<float>(flag.width), static_cast<float>(flag.height) };
                Rectangle fDst = { flagX, flagY, flagW, flagH };
                DrawTexturePro(flag, fSrc, fDst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, purpleAlpha));
            }

            std::string teamNameUpper = toUpper(scoringTeam.getName());
            float fontSizePurple = 34.0f;
            Vector2 nameSize = MeasureTextEx(font, teamNameUpper.c_str(), fontSizePurple, 2.0f);
            float nameX = centerX - nameSize.x * 0.5f;
            float nameY = purpleY + 20.0f + (purpleH - 14.0f - nameSize.y) * 0.5f;

            DrawTextEx(font, teamNameUpper.c_str(), { nameX, nameY }, fontSizePurple, 2.0f, Fade(WHITE, purpleAlpha));
        }
    }

    void drawPenaltyHud(const Match& match) const {
        if (match.getPhase() != MatchPhase::PenaltyShootout) return;

        const auto& ps = match.getPenalties();
        float centerX = virtualWidth * 0.5f;

        float barW = 420.0f;
        float barH = 44.0f;
        float barX = 120.0f;
        float barY = 82.0f;
        DrawRectangleRounded({ barX, barY, barW, barH }, 0.35f, 8, Fade(BLACK, 0.72f));
        DrawRectangleRoundedLinesEx({ barX, barY, barW, barH }, 0.35f, 8, 1.5f, Fade(GOLD, 0.55f));

        auto drawDots = [&](float startX, const std::vector<PenaltyResult>& kicks) {
            const float r = 8.0f;
            const float step = 22.0f;
            for (int i = 0; i < 5; ++i) {
                Vector2 pos = { startX + i * step, barY + barH * 0.5f };
                if (i < static_cast<int>(kicks.size())) {
                    Color col = (kicks[i] == PenaltyResult::Scored)
                        ? Color{ 50, 220, 90, 255 }
                        : Color{ 230, 60, 60, 255 };
                    DrawCircleV(pos, r, col);
                    DrawCircleLines(static_cast<int>(pos.x), static_cast<int>(pos.y), r, BLACK);
                } else {
                    DrawCircleV(pos, r, Fade(WHITE, 0.15f));
                    DrawCircleLines(static_cast<int>(pos.x), static_cast<int>(pos.y), r, Fade(WHITE, 0.55f));
                }
            }
        };

        drawDots(barX + 34.0f, ps.leftKicks);

        const char* penScore = TextFormat("%d : %d", ps.scoreLeft, ps.scoreRight);
        Vector2 scSz = MeasureTextEx(font, penScore, 24.0f, 1.5f);
        DrawTextEx(font, penScore, { barX + (barW - scSz.x) * 0.5f, barY + (barH - scSz.y) * 0.5f }, 24.0f, 1.5f, GOLD);

        drawDots(barX + barW - 122.0f, ps.rightKicks);

        if (ps.subPhase == PenaltySubPhase::Aiming) {
            const char* hint = (ps.shooterSide == Side::Left) ? "YOUR SHOT!" : "SAVE THE SHOT!";
            Vector2 hSz = MeasureTextEx(font, hint, 28.0f, 2.0f);
            DrawTextEx(font, hint, { centerX - hSz.x * 0.5f, 92.0f }, 28.0f, 2.0f, GOLD);
        } else if (ps.subPhase == PenaltySubPhase::ResultPause) {
            const char* resTxt = ps.lastKickScored ? "GOAL!" : "MISS!";
            Color resCol = ps.lastKickScored ? Color{ 80, 240, 110, 255 } : Color{ 240, 80, 80, 255 };
            Vector2 rSz = MeasureTextEx(font, resTxt, 44.0f, 2.5f);
            DrawTextEx(font, resTxt, { centerX - rSz.x * 0.5f + 2.0f, virtualHeight * 0.5f - 20.0f + 2.0f }, 44.0f, 2.5f, Fade(BLACK, 0.7f));
            DrawTextEx(font, resTxt, { centerX - rSz.x * 0.5f, virtualHeight * 0.5f - 20.0f }, 44.0f, 2.5f, resCol);
        }
    }

    void drawEndOverlay(const Match& match) const {
        if (match.getPhase() != MatchPhase::Finished) return;

        float openTime = std::min(endAnimTimer, 0.9f);
        float textFadeTime = std::max(0.0f, endAnimTimer - 0.85f);

        const float boardScale = 0.2f;
        const float flagScale = 0.04f;

        float topW = goalBannerTex1.width * boardScale;
        float topH = goalBannerTex1.height * boardScale;
        float botW = goalBannerTex2.width * boardScale;
        float botH = goalBannerTex2.height * boardScale;

        float boardX = (virtualWidth - topW) * 0.5f;
        float boardY = 420.0f;

        float p3 = std::clamp((openTime - 0.6f) / 0.3f, 0.0f, 1.0f);
        float p3Smooth = easeOutCubic(p3);
        float startBotY = boardY + 10.0f;
        float targetBotY = boardY + topH - 31.0f;
        float currentBotY = startBotY + (targetBotY - startBotY) * p3Smooth;
        float botX = boardX + (topW - botW) * 0.5f + 12.5f;

        if (openTime > 0.6f) {
            Rectangle botSrc = { 0.0f, 0.0f, static_cast<float>(goalBannerTex2.width), static_cast<float>(goalBannerTex2.height) };
            Rectangle botDst = { botX, currentBotY, botW, botH };
            DrawTexturePro(goalBannerTex2, botSrc, botDst, { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        float p1 = std::clamp(openTime / 0.4f, 0.0f, 1.0f);
        float p1Smooth = easeOutCubic(p1);

        float currentSrcW = goalBannerTex1.width * p1Smooth;
        float cropSrcX = (goalBannerTex1.width - currentSrcW) * 0.5f;
        float currentDstW = topW * p1Smooth;
        float dstOffsetX = (topW - currentDstW) * 0.5f;

        Rectangle topSrc = { cropSrcX, 0.0f, currentSrcW, static_cast<float>(goalBannerTex1.height) };
        Rectangle topDst = { boardX + dstOffsetX, boardY, currentDstW, topH };
        DrawTexturePro(goalBannerTex1, topSrc, topDst, { 0.0f, 0.0f }, 0.0f, WHITE);

        if (endAnimTimer >= 0.85f) {
            float textAlpha = std::clamp(textFadeTime / 0.3f, 0.0f, 1.0f);

            Color goldColor   = Fade(GOLD, textAlpha);
            Color whiteColor  = Fade(WHITE, textAlpha);
            Color shadowColor = Fade(BLACK, textAlpha * 0.7f);
            Color penColor = Fade(WHITE, 0.9f);

            float boardCenterX = boardX + topW * 0.5f;
            float letterSpacing = 2.0f;

            const char* statusText = match.hasPenalties()
                ? "PENALTIES"
                : ((match.getDisplayMatchSeconds() > 90 * 60) ? "EXTRA TIME" : "FULL TIME");
            float statusFontSize = 22.0f;
            float statusWidth = MeasureTextEx(font, statusText, statusFontSize, letterSpacing).x;
            float statusX = boardCenterX - statusWidth * 0.5f;
            float statusY = boardY + 25.0f;

            DrawTextEx(font, statusText, { statusX + 2.0f, statusY + 2.0f }, statusFontSize, letterSpacing, shadowColor);
            DrawTextEx(font, statusText, { statusX, statusY }, statusFontSize, letterSpacing, goldColor);

            float goalsFontSize = 28.0f;
            float goalsY = currentBotY + botH * 0.5f - 12.0f;

            std::string leftGoals = buildGoalString(match, Side::Left);
            if (!leftGoals.empty()) {
                float leftGoalsX = botX + 50.0f;
                DrawTextEx(font, leftGoals.c_str(), { leftGoalsX + 2.0f, goalsY + 2.0f }, goalsFontSize, letterSpacing, shadowColor);
                DrawTextEx(font, leftGoals.c_str(), { leftGoalsX, goalsY }, goalsFontSize, letterSpacing, whiteColor);
            }

            std::string rightGoals = buildGoalString(match, Side::Right);
            if (!rightGoals.empty()) {
                float rightGoalsWidth = MeasureTextEx(font, rightGoals.c_str(), goalsFontSize, letterSpacing).x;
                float rightGoalsX = botX + botW - 50.0f - rightGoalsWidth;
                DrawTextEx(font, rightGoals.c_str(), { rightGoalsX + 2.0f, goalsY + 2.0f }, goalsFontSize, letterSpacing, shadowColor);
                DrawTextEx(font, rightGoals.c_str(), { rightGoalsX, goalsY }, goalsFontSize, letterSpacing, whiteColor);
            }

            const char* scoreText = TextFormat("%d : %d", match.getScoreLeft(), match.getScoreRight());
            float scoreFontSize = 38.0f;
            float scoreWidth = MeasureTextEx(font, scoreText, scoreFontSize, letterSpacing).x;
            float scoreX = boardCenterX - scoreWidth * 0.5f;
            float scoreY = boardY + 56.0f;

            DrawTextEx(font, scoreText, { scoreX + 2.0f, scoreY + 2.0f }, scoreFontSize, letterSpacing, shadowColor);
            DrawTextEx(font, scoreText, { scoreX, scoreY }, scoreFontSize, letterSpacing, whiteColor);

            float leftEdge = scoreX;
            float rightEdge = scoreX + scoreWidth;

            if (match.hasPenalties()) {
                const auto& ps = match.getPenalties();
                float penFontSize = 24.0f;
                float penY = scoreY + 8.0f;
                float penGap = 10.0f;

                const char* leftPenTxt = TextFormat("(%d)", ps.scoreLeft);
                const char* rightPenTxt = TextFormat("(%d)", ps.scoreRight);

                float leftPenW = MeasureTextEx(font, leftPenTxt, penFontSize, letterSpacing).x;
                float rightPenW = MeasureTextEx(font, rightPenTxt, penFontSize, letterSpacing).x;

                float leftPenX = scoreX - penGap - leftPenW;
                float rightPenX = scoreX + scoreWidth + penGap;

                DrawTextEx(font, leftPenTxt, { leftPenX + 2.0f, penY + 2.0f }, penFontSize, letterSpacing, shadowColor);
                DrawTextEx(font, leftPenTxt, { leftPenX, penY }, penFontSize, letterSpacing, penColor);

                DrawTextEx(font, rightPenTxt, { rightPenX + 2.0f, penY + 2.0f }, penFontSize, letterSpacing, shadowColor);
                DrawTextEx(font, rightPenTxt, { rightPenX, penY }, penFontSize, letterSpacing, penColor);

                leftEdge  = leftPenX;
                rightEdge = rightPenX + rightPenW;
            }

            std::string leftName = toUpper(match.getLeftTeam().getName());
            std::string rightName = toUpper(match.getRightTeam().getName());
            float teamFontSize = 30.0f;
            float leftNameWidth = MeasureTextEx(font, leftName.c_str(), teamFontSize, letterSpacing).x;

            float teamY = boardY + 60.0f;
            float scoreGap = 32.0f;

            float leftX = leftEdge - scoreGap - leftNameWidth;
            DrawTextEx(font, leftName.c_str(), { leftX + 2.0f, teamY + 2.0f }, teamFontSize, letterSpacing, shadowColor);
            DrawTextEx(font, leftName.c_str(), { leftX, teamY }, teamFontSize, letterSpacing, whiteColor);

            float rightX = rightEdge + scoreGap;
            DrawTextEx(font, rightName.c_str(), { rightX + 2.0f, teamY + 2.0f }, teamFontSize, letterSpacing, shadowColor);
            DrawTextEx(font, rightName.c_str(), { rightX, teamY }, teamFontSize, letterSpacing, whiteColor);
        }

        if (endAnimTimer > 0.4f) {
            float featherTime = endAnimTimer - 0.4f;
            float p2 = std::clamp(featherTime / 0.2f, 0.0f, 1.0f);
            float popScale = easeOutCubic(p2);

            float swingAngle = 25.0f * std::exp(-4.5f * featherTime) * std::sin(16.0f * featherTime);
            float windAngle = 1.5f * std::sin(static_cast<float>(GetTime()) * 2.5f);

            Texture2D leftFlag = match.getLeftTeam().getFlagTexture();
            if (leftFlag.id > 0) {
                float fW = leftFlag.width * flagScale;
                float fH = leftFlag.height * flagScale;
                Rectangle srcL = { 0.0f, 0.0f, static_cast<float>(leftFlag.width), static_cast<float>(leftFlag.height) };
                Rectangle dstL = { boardX + 140.0f, boardY + topH - 15.0f, fW * popScale, fH * popScale };
                Vector2 originL = { (fW - 10.0f) * popScale, (fH - 10.0f) * popScale };
                DrawTexturePro(leftFlag, srcL, dstL, originL, -swingAngle + windAngle, WHITE);
            }

            Texture2D rightFlag = match.getRightTeam().getRightFlagTexture();
            if (rightFlag.id > 0) {
                float fW = rightFlag.width * flagScale;
                float fH = rightFlag.height * flagScale;
                Rectangle srcP = { 0.0f, 0.0f, static_cast<float>(rightFlag.width), static_cast<float>(rightFlag.height) };
                Rectangle dstP = { boardX + topW - 110.0f, boardY + topH - 15.0f, fW * popScale, fH * popScale };
                Vector2 originP = { 10.0f * popScale, (fH - 10.0f) * popScale };
                DrawTexturePro(rightFlag, srcP, dstP, originP, swingAngle + windAngle, WHITE);
            }
        }

        if (endAnimTimer < 0.3f) {
            float flashProgress = endAnimTimer / 0.3f;
            float flashRadius = 20.0f + flashProgress * 180.0f;
            unsigned char flashAlpha = static_cast<unsigned char>(220.0f * (1.0f - flashProgress));

            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient(static_cast<int>(boardX + topW * 0.5f),
                               static_cast<int>(boardY + topH * 0.5f),
                               flashRadius,
                               Color{ 255, 230, 150, flashAlpha },
                               Color{ 255, 200, 50, 0 });
            EndBlendMode();
        }
    }

    void drawTurnRings(const Match& match) const {
        MatchPhase phase = match.getPhase();
        bool isPlayablePhase = (phase == MatchPhase::RegularTime || phase == MatchPhase::ExtraTime);
        if (!isPlayablePhase || match.isAnyObjectMoving()) return;

        Side turn = match.getCurrentTurn();
        const Team& activeTeam = (turn == Side::Left)
            ? match.getLeftTeam()
            : match.getRightTeam();

        Color fillColor = (turn == Side::Left)
            ? Color{ 70, 195, 255, 255 }
            : Color{ 255, 25, 25, 255 };

        Color borderColor = (turn == Side::Left)
            ? Color{ 30, 130, 220, 255 }
            : Color{ 220, 0, 15, 255 };

        float t = static_cast<float>(GetTime());
        float pulse = 0.5f + 0.5f * std::sin(t * 4.5f);

        float fillAlpha   = 0.55f + pulse * 0.25f;
        float borderAlpha = 0.80f + pulse * 0.20f;

        for (const auto& puck : activeTeam.getPucks()) {
            Vector2 pos = puck.getPosition();
            float r = puck.getRadius() + 8.0f + pulse * 5.0f;

            DrawCircleV(pos, r, Fade(fillColor, fillAlpha));
            DrawRing(pos, r - 2.0f, r + 1.0f, 0.0f, 360.0f, 32, Fade(borderColor, borderAlpha));
        }
    }

public:
    MatchRenderer(Texture2D stadium, Texture2D pitch, Texture2D ball, Texture2D goal, ScoreboardTextures sc, Font euroFont, Audio sounds, int vWidth = 1280, int vHeight = 720)
        : stadiumTex(stadium), pitchTex(pitch), ballTex(ball), goalTex(goal), font(euroFont), sounds(sounds),
          virtualWidth(vWidth), virtualHeight(vHeight) {
        introCardTex = sc.introCard;
        scoreBoardTex = sc.matchHud;
        goalBannerTex1 = sc.goalBanner1;
        goalBannerTex2 = sc.goalBanner2;
        endOverlayTex = sc.endOverlay;
    }

    void reset() {
        introSlideProgress = 0.0f;
        goalAnimTimer = 0.0f;
        endAnimTimer = 0.0f;
        prevPhase = MatchPhase::Intro;
        introMusicVol = 0.0f;
        crowdVol = 0.35f;
        introAnimTimer = 0.0f;
        drumTimer = static_cast<float>(GetRandomValue(8, 18));

        if (sounds.crowd.frameCount > 0) StopSound(sounds.crowd);
        if (sounds.drums.frameCount > 0) StopSound(sounds.drums);
        if (sounds.intro.frameCount > 0) StopSound(sounds.intro);
        if (sounds.whistle.frameCount > 0) StopSound(sounds.whistle);
        if (sounds.endWhistle.frameCount > 0) StopSound(sounds.endWhistle);
    }

    void update(float dt, const Match& match) {
        MatchPhase curPhase = match.getPhase();

        if (curPhase == MatchPhase::Intro) {
            introAnimTimer += dt;
            if (sounds.intro.frameCount > 0 && !IsSoundPlaying(sounds.intro)) {
                PlaySound(sounds.intro);
            }
            introMusicVol = std::min(1.0f, introMusicVol + dt * 1.5f);
            crowdVol = 0.35f;
        } else {
            introAnimTimer = 0.0f;
            introMusicVol = std::max(0.0f, introMusicVol - dt * 0.8f);
            crowdVol = std::min(1.0f, crowdVol + dt * 0.5f);

            if (introMusicVol <= 0.01f && sounds.intro.frameCount > 0 && IsSoundPlaying(sounds.intro)) {
                StopSound(sounds.intro);
            }
        }

        if (sounds.intro.frameCount > 0) SetSoundVolume(sounds.intro, introMusicVol * 0.80f);
        if (sounds.crowd.frameCount > 0)     SetSoundVolume(sounds.crowd, crowdVol);

        if (curPhase != prevPhase) {
            if ((prevPhase == MatchPhase::Intro && curPhase == MatchPhase::RegularTime) ||
                (prevPhase == MatchPhase::GoalCelebration && (curPhase == MatchPhase::RegularTime || curPhase == MatchPhase::ExtraTime)) ||
                (prevPhase == MatchPhase::RegularTime && curPhase == MatchPhase::ExtraTime) ||
                curPhase == MatchPhase::PenaltyShootout) {
                if (sounds.whistle.frameCount > 0) PlaySound(sounds.whistle);
            }

            if (curPhase == MatchPhase::Finished) {
                if (sounds.endWhistle.frameCount > 0) PlaySound(sounds.endWhistle);
            }
        }

        if (curPhase != MatchPhase::Finished) {
            if (sounds.crowd.frameCount > 0 && !IsSoundPlaying(sounds.crowd)) {
                PlaySound(sounds.crowd);
            }
        } else {
            if (sounds.crowd.frameCount > 0 && IsSoundPlaying(sounds.crowd)) {
                StopSound(sounds.crowd);
            }
        }

        if (curPhase == MatchPhase::RegularTime || curPhase == MatchPhase::ExtraTime) {
            drumTimer -= dt;
            if (drumTimer <= 0.0f) {
                if (sounds.drums.frameCount > 0 && !IsSoundPlaying(sounds.drums)) {
                    PlaySound(sounds.drums);
                }
                drumTimer = static_cast<float>(GetRandomValue(12, 28));
            }
        }

        if (match.getPhase() == MatchPhase::GoalCelebration) {
            if (prevPhase != MatchPhase::GoalCelebration && sounds.goal.frameCount > 0) {
                PlaySound(sounds.goal);
            }
            introSlideProgress = std::max(0.0f, introSlideProgress - dt * 3.5f);
            goalAnimTimer += dt;
            endAnimTimer = 0.0f;
        } else if (match.getPhase() == MatchPhase::Finished) {
            introSlideProgress = std::max(0.0f, introSlideProgress - dt * 3.5f);
            goalAnimTimer = 0.0f;
            endAnimTimer += dt;
        } else {
            introSlideProgress = std::min(1.0f, introSlideProgress + dt * 1.6f);
            goalAnimTimer = 0.0f;
            endAnimTimer = 0.0f;
        }

        prevPhase = curPhase;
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

        drawTurnRings(match);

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
        drawPenaltyHud(match);
        drawGoalBanner(match);
        drawEndOverlay(match);
        drawIntro(match);
    }
};