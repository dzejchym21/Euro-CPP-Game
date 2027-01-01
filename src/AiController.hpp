#pragma once
#include "raylib.h"
#include "raymath.h"
#include "Team.hpp"
#include "Pitch.hpp"
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <span>

class AiController {
private:
    struct ShotCandidate {
        std::size_t puckIndex = 0;
        Vector2 velocity = { 0.0f, 0.0f };
        float score = -1000.0f;
    };

    float thinkTimer = 0.0f;
    float thinkDuration = 0.75f;
    bool hasPlannedShot = false;
    ShotCandidate plannedShot;
    std::mt19937 rng{ std::random_device{}() };

    bool isPathClear(Vector2 a, Vector2 b, float clearanceRadius,
                        std::span<const Puck> leftPucks,
                        std::span<const Puck> rightPucks,
                        Vector2 ignorePos) const {
        Vector2 ab = Vector2Subtract(b, a);
        float lenSq = Vector2LengthSqr(ab);
        if (lenSq < 1e-4f) return true;

        auto hitsObstacle = [&](const Puck& p) {
            Vector2 pos = p.getPosition();
            if (Vector2DistanceSqr(pos, ignorePos) < 1.0f) return false;

            float t = std::clamp(Vector2DotProduct(Vector2Subtract(pos, a), ab) / lenSq, 0.0f, 1.0f);
            Vector2 closest = Vector2Add(a, Vector2Scale(ab, t));
            return Vector2Distance(pos, closest) < (p.getRadius() + clearanceRadius);
        };

        return !std::ranges::any_of(leftPucks, hitsObstacle) &&
               !std::ranges::any_of(rightPucks, hitsObstacle);
    }

    bool isOwnGoalGuarded(std::span<const Puck> ownPucks, Vector2 ownGoalCenter, float guardRadius = 115.0f) const {
        return std::ranges::any_of(ownPucks, [&](const Puck& p) {
            return Vector2Distance(p.getPosition(), ownGoalCenter) <= guardRadius;
        });
    }

    ShotCandidate evaluateGoalShot(std::size_t puckIdx,
                                   const Puck& puck,
                                   Vector2 targetGoalPoint,
                                   bool isBankShot,
                                   const Ball& ball,
                                   std::span<const Puck> leftPucks,
                                   std::span<const Puck> rightPucks,
                                   float maxShotSpeed) const {
        ShotCandidate candidate{ .puckIndex = puckIdx };
        Vector2 bPos = ball.getPosition();
        Vector2 pPos = puck.getPosition();

        Vector2 ballToTarget = Vector2Subtract(targetGoalPoint, bPos);
        float distBallToTarget = Vector2Length(ballToTarget);
        if (distBallToTarget < 1e-3f) return candidate;

        Vector2 dirToGoal = Vector2Scale(ballToTarget, 1.0f / distBallToTarget);
        float hitDist = puck.getRadius() + ball.getRadius();
        Vector2 hitPoint = Vector2Subtract(bPos, Vector2Scale(dirToGoal, hitDist));

        Vector2 puckToHit = Vector2Subtract(hitPoint, pPos);
        float distPuckToHit = Vector2Length(puckToHit);
        if (distPuckToHit < 1e-3f) return candidate;

        Vector2 shotDir = Vector2Scale(puckToHit, 1.0f / distPuckToHit);
        float alignment = Vector2DotProduct(shotDir, dirToGoal);
        if (alignment < 0.20f) return candidate;

        if (!isPathClear(pPos, hitPoint, puck.getRadius() * 0.85f, leftPucks, rightPucks, pPos)) {
            return candidate;
        }
        bool ballPathClear = isPathClear(bPos, targetGoalPoint, ball.getRadius() * 0.8f, leftPucks, rightPucks, pPos);

        float score = 60.0f
                    + alignment * 35.0f
                    - (distPuckToHit + distBallToTarget) * 0.03f
                    - (ballPathClear ? 0.0f : 35.0f)
                    - (isBankShot ? 14.0f : 0.0f);

        float neededSpeed = std::clamp((distPuckToHit + distBallToTarget) * 1.45f, maxShotSpeed * 0.55f, maxShotSpeed);
        candidate.velocity = Vector2Scale(shotDir, neededSpeed);
        candidate.score = score;
        return candidate;
    }

    ShotCandidate chooseBestAction(const Team& aiTeam,
                                   const Team& opponentTeam,
                                   const Ball& ball,
                                   const Pitch& pitch,
                                   Side aiSide,
                                   float skill) {
        auto aiPucks = aiTeam.getPucks();
        auto oppPucks = opponentTeam.getPucks();
        auto leftPucks = (aiSide == Side::Left) ? aiPucks : oppPucks;
        auto rightPucks = (aiSide == Side::Left) ? oppPucks : aiPucks;

        Rectangle bounds = pitch.getBounds();
        const auto& posts = pitch.getGoalPosts();

        float oppGoalX = (aiSide == Side::Left) ? posts[2].x : posts[0].x;
        float oppTopY = (aiSide == Side::Left) ? posts[2].y : posts[0].y;
        float oppBotY = (aiSide == Side::Left) ? posts[3].y : posts[1].y;
        float oppMidY = (oppTopY + oppBotY) * 0.5f;

        Vector2 ownGoalCenter = (aiSide == Side::Left)
            ? Vector2{ posts[0].x + 32.0f, (posts[0].y + posts[1].y) * 0.5f }
        : Vector2{ posts[2].x - 32.0f, (posts[2].y + posts[3].y) * 0.5f };

        std::vector<Vector2> directTargets = {
            { oppGoalX, oppMidY },
            { oppGoalX, oppMidY + 22.0f },
            { oppGoalX, oppMidY - 22.0f },
            { oppGoalX, oppTopY + 30.0f },
            { oppGoalX, oppBotY - 30.0f }
        };

        std::vector<Vector2> bankTargets;
        if (skill >= 0.50f) {
            float topWallY = bounds.y + ball.getRadius();
            float botWallY = bounds.y + bounds.height - ball.getRadius();
            bankTargets.push_back({ oppGoalX, 2.0f * topWallY - oppMidY });
            bankTargets.push_back({ oppGoalX, 2.0f * botWallY - oppMidY });
        }

        const float maxShotSpeed = 950.0f;
        std::vector<ShotCandidate> candidates;

        for (std::size_t i = 0; i < aiPucks.size(); ++i) {
            for (const auto& target : directTargets) {
                if (auto c = evaluateGoalShot(i, aiPucks[i], target, false, ball, leftPucks, rightPucks, maxShotSpeed); c.score > 0.0f) {
                    candidates.push_back(c);
                }
            }
            for (const auto& bTarget : bankTargets) {
                if (auto c = evaluateGoalShot(i, aiPucks[i], bTarget, true, ball, leftPucks, rightPucks, maxShotSpeed); c.score > 0.0f) {
                    candidates.push_back(c);
                }
            }
        }

        std::ranges::sort(candidates, std::ranges::greater{}, &ShotCandidate::score);
        float bestAttackScore = candidates.empty() ? -1000.0f : candidates.front().score;

        if (skill >= 0.40f && !isOwnGoalGuarded(aiPucks, ownGoalCenter) && bestAttackScore < 72.0f && !aiPucks.empty()) {
            auto defenderIt = std::ranges::min_element(aiPucks, {}, [&](const Puck& p) {
                return Vector2DistanceSqr(p.getPosition(), ownGoalCenter);
            });
            std::size_t bestDefender = static_cast<std::size_t>(std::distance(aiPucks.begin(), defenderIt));

            Vector2 toGoal = Vector2Subtract(ownGoalCenter, defenderIt->getPosition());
            float dist = Vector2Length(toGoal);
            if (dist > 15.0f) {
                Vector2 dir = Vector2Scale(toGoal, 1.0f / dist);
                float defendSpeed = std::clamp(dist * 1.65f, 180.0f, maxShotSpeed * 0.65f);
                return ShotCandidate{ bestDefender, Vector2Scale(dir, defendSpeed), 75.0f };
            }
        }

        if (!candidates.empty()) {
            std::size_t pickIdx = 0;
            if (skill < 0.45f && candidates.size() > 1) {
                std::uniform_int_distribution<std::size_t> pickDist(0, std::min<std::size_t>(2, candidates.size() - 1));
                pickIdx = pickDist(rng);
            }
            return candidates[pickIdx];
        }

        auto closestIt = std::ranges::min_element(aiPucks, {}, [&](const Puck& p) {
            return Vector2DistanceSqr(p.getPosition(), ball.getPosition());
        });
        std::size_t closestIdx = static_cast<std::size_t>(std::distance(aiPucks.begin(), closestIt));
        Vector2 toBall = Vector2Normalize(Vector2Subtract(ball.getPosition(), closestIt->getPosition()));
        return ShotCandidate{ closestIdx, Vector2Scale(toBall, maxShotSpeed * 0.7f), 10.0f };
    }

    Vector2 applySkillError(Vector2 velocity, float skill) {
        float errorChance = (skill >= 0.85f) ? 0.1f
                      : (skill >= 0.50f) ? 0.50f
                      : 0.90f;

        std::bernoulli_distribution shouldMiss(errorChance);
        if (!shouldMiss(rng)) {
            return velocity;
        }

        float maxAngleError = std::max(0.08f, (1.0f - skill) * 0.35f);
        float maxSpeedError = (1.0f - skill) * 0.18f;

        std::uniform_real_distribution<float> angleDist(-maxAngleError, maxAngleError);
        std::uniform_real_distribution<float> speedDist(1.0f - maxSpeedError, 1.0f + maxSpeedError);

        Vector2 rotated = Vector2Rotate(velocity, angleDist(rng));
        return Vector2Scale(rotated, speedDist(rng));
    }

public:
    void resetTurn() {
        thinkTimer = 0.0f;
        hasPlannedShot = false;
    }

    bool update(float dt,
                Team& aiTeam,
                const Team& opponentTeam,
                const Ball& ball,
                const Pitch& pitch,
                Side aiSide,
                bool canShoot,
                float skill) {
        if (!canShoot) {
            resetTurn();
            return false;
        }

        if (!hasPlannedShot) {
            plannedShot = chooseBestAction(aiTeam, opponentTeam, ball, pitch, aiSide, skill);
            plannedShot.velocity = applySkillError(plannedShot.velocity, skill);
            hasPlannedShot = true;
            thinkTimer = 0.0f;
        }

        thinkTimer += dt;
        if (thinkTimer >= thinkDuration) {
            auto pucks = aiTeam.getPucks();
            if (plannedShot.puckIndex < pucks.size()) {
                pucks[plannedShot.puckIndex].setVelocity(plannedShot.velocity);
            }
            resetTurn();
            return true;
        }

        return false;
    }
};