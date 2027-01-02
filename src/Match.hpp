#pragma once
#include "raylib.h"
#include "Team.hpp"
#include "Pitch.hpp"
#include "AimController.hpp"
#include "AiController.hpp"
#include <chrono>
#include <algorithm>
#include <vector>

enum class PlayerControl {
    Human,
    AI
};

enum class AiDifficulty {
    Easy,
    Medium,
    Hard
};

struct GoalEvent {
    Side scorer;
    int minute;
    bool isExtraTime;
};

struct MatchRules {
    bool allowDraw;
    std::chrono::seconds realMatchDuration{180};
    std::chrono::seconds extraTimeDuration{60};
    PlayerControl leftControl = PlayerControl::Human;
    PlayerControl rightControl = PlayerControl::AI;
    AiDifficulty aiDifficulty = AiDifficulty::Medium;
};

enum class MatchPhase {
    Intro,
    RegularTime,
    ExtraTime,
    GoalCelebration,
    PenaltyShootout,
    Finished
};

enum class PenaltyResult {
    Scored,
    Missed
};

enum class PenaltySubPhase {
    Prepare,
    Aiming,
    ShotInPlay,
    ResultPause
};

enum class MatchType {
    QuickMatch,
    GroupStage,
    Quarterfinal,
    Semifinal,
    Final
};

struct PenaltyShootoutState {
    std::vector<PenaltyResult> leftKicks;
    std::vector<PenaltyResult> rightKicks;
    int scoreLeft = 0;
    int scoreRight = 0;
    Side shooterSide = Side::Left;
    PenaltySubPhase subPhase = PenaltySubPhase::Prepare;
    bool lastKickScored = false;
    float timer = 0.0f;
};

struct MatchResult {
    int scoreLeft;
    int scoreRight;
};

class Match {
private:
    Team leftTeam;
    Team rightTeam;
    Pitch pitch;
    Ball ball;
    AimController aim;
    AiController ai;
    MatchRules rules;
    std::vector<GoalEvent> goals;

    MatchPhase phase = MatchPhase::Intro;
    MatchPhase phaseBeforeGoal = MatchPhase::RegularTime;

    MatchType type = MatchType::QuickMatch;

    int scoreLeft = 0;
    int scoreRight = 0;
    Side currentTurn = Side::Left;
    Side lastScorer = Side::Left;
    int lastGoalMinute = 1;

    PenaltyShootoutState penalties;

    std::chrono::duration<float> elapsedTime{0.0f};
    float stateTimer = 0.0f;

    float getEffectiveSkill(const Team& team) const {
        float diffBase = 0.65f;
        if (rules.aiDifficulty == AiDifficulty::Easy) diffBase = 0.30f;
        else if (rules.aiDifficulty == AiDifficulty::Hard) diffBase = 0.96f;

        float ratingNorm = std::clamp(static_cast<float>(team.getRating()) / 100.0f, 0.0f, 1.0f);
        return std::clamp(ratingNorm * 0.35f + diffBase * 0.65f, 0.15f, 1.0f);
    }

    void resetPositions() {
        auto bounds = pitch.getBounds();
        float centerX = bounds.x + bounds.width / 2.0f;
        float centerY = bounds.y + bounds.height / 2.0f;

        ball.reset({centerX, centerY});
        leftTeam.setupFormation(bounds);
        rightTeam.setupFormation(bounds);
        ai.resetTurn();
    }

    void updatePhysics(float dt) {
        auto leftPucks = leftTeam.getPucks();
        auto rightPucks = rightTeam.getPucks();

        for (auto& puck : leftPucks) {
            updateMovement(puck, dt);
            pitch.handleCollision(puck, false);
            resolveCollision(puck, ball);
        }

        for (auto& puck : rightPucks) {
            updateMovement(puck, dt);
            pitch.handleCollision(puck, false);
            resolveCollision(puck, ball);
        }

        for (std::size_t i = 0; i < leftPucks.size(); ++i) {
            for (std::size_t j = i + 1; j < leftPucks.size(); ++j) {
                resolveCollision(leftPucks[i], leftPucks[j]);
            }
            for (std::size_t j = 0; j < rightPucks.size(); j++) {
                resolveCollision(rightPucks[j], leftPucks[i]);
            }
        }

        for (std::size_t i = 0; i < rightPucks.size(); ++i) {
            for (std::size_t j = i + 1; j < rightPucks.size(); ++j) {
                resolveCollision(rightPucks[i], rightPucks[j]);
            }
        }

        updateMovement(ball, dt);
        pitch.handleCollision(ball, true);
    }

    void checkGoals() {
        GoalResult goal = pitch.checkGoal(ball);
        if (goal == GoalResult::LeftTeamScored) {
            scoreLeft++;
            lastScorer = Side::Left;
            lastGoalMinute = (getDisplayMatchSeconds() / 60) + 1;
            goals.push_back(GoalEvent{
                .scorer = Side::Left,
                .minute = (getDisplayMatchSeconds() / 60) + 1,
                .isExtraTime = (phase == MatchPhase::ExtraTime),
            });
            phaseBeforeGoal = phase;
            stateTimer = 0.0f;
            phase = MatchPhase::GoalCelebration;
        } else if (goal == GoalResult::RightTeamScored) {
            scoreRight++;
            lastScorer = Side::Right;
            lastGoalMinute = (getDisplayMatchSeconds() / 60) + 1;
            goals.push_back(GoalEvent{
                .scorer = Side::Right,
                .minute = (getDisplayMatchSeconds() / 60) + 1,
                .isExtraTime = (phase == MatchPhase::ExtraTime),
            });
            phaseBeforeGoal = phase;
            stateTimer = 0.0f;
            phase = MatchPhase::GoalCelebration;
        }
    }

    void setupPenaltyKickPositions() {
        auto bounds = pitch.getBounds();
        float centerY = bounds.y + bounds.height * 0.5f;
        float penaltySpotX = bounds.x + bounds.width - 230.0f;
        float goalLineX = bounds.x + bounds.width - 28.0f;

        ball.reset({ penaltySpotX, centerY });

        Team& shooterTeam = (penalties.shooterSide == Side::Left) ? leftTeam : rightTeam;
        Team& keeperTeam  = (penalties.shooterSide == Side::Left) ? rightTeam : leftTeam;

        auto sPucks = shooterTeam.getPucks();
        auto kPucks = keeperTeam.getPucks();

        if (!sPucks.empty()) {
            sPucks[0].setPosition({ penaltySpotX - 110.0f, centerY });
            sPucks[0].setVelocity({ 0.0f, 0.0f });
        }
        if (!kPucks.empty()) {
            kPucks[0].setPosition({ goalLineX, centerY });
            kPucks[0].setVelocity({ 0.0f, 0.0f });
        }

        for (std::size_t i = 1; i < sPucks.size(); ++i) {
            sPucks[i].setPosition({ -1000.0f, -1000.0f });
            sPucks[i].setVelocity({ 0.0f, 0.0f });
        }
        for (std::size_t i = 1; i < kPucks.size(); ++i) {
            kPucks[i].setPosition({ -1000.0f, -1000.0f });
            kPucks[i].setVelocity({ 0.0f, 0.0f });
        }
    }

    bool isShootoutOver() const {
        int lCount = static_cast<int>(penalties.leftKicks.size());
        int rCount = static_cast<int>(penalties.rightKicks.size());

        if (lCount <= 5 && rCount <= 5) {
            int remLeft = 5 - lCount;
            int remRight = 5 - rCount;
            if (penalties.scoreLeft > penalties.scoreRight + remRight) return true;
            if (penalties.scoreRight > penalties.scoreLeft + remLeft) return true;
        }

        if (lCount >= 5 && lCount == rCount && penalties.scoreLeft != penalties.scoreRight) {
            return true;
        }

        return false;
    }

    void updatePenaltyShootout(float dt, Vector2 virtualMouse) {
        if (penalties.subPhase == PenaltySubPhase::Prepare) {
            setupPenaltyKickPositions();
            penalties.timer = 0.0f;
            penalties.subPhase = PenaltySubPhase::Aiming;
            return;
        }

        if (penalties.subPhase == PenaltySubPhase::Aiming) {
            PlayerControl shooterCtrl = (penalties.shooterSide == Side::Left) ? rules.leftControl : rules.rightControl;
            Team& shooterTeam = (penalties.shooterSide == Side::Left) ? leftTeam : rightTeam;
            Team& keeperTeam  = (penalties.shooterSide == Side::Left) ? rightTeam : leftTeam;

            auto sPucks = shooterTeam.getPucks();
            auto kPucks = keeperTeam.getPucks();

            if (shooterCtrl == PlayerControl::Human) {
                if (aim.update(sPucks, penalties.shooterSide, true, virtualMouse)) {
                    int diveDir = GetRandomValue(-1, 1);
                    float diveSpeed = 240.0f + getEffectiveSkill(keeperTeam) * 140.0f;
                    if (!kPucks.empty()) {
                        kPucks[0].setVelocity({ 0.0f, diveDir * diveSpeed });
                    }

                    penalties.timer = 0.0f;
                    penalties.subPhase = PenaltySubPhase::ShotInPlay;
                }
            } else {
                aim.update(kPucks, (penalties.shooterSide == Side::Left) ? Side::Right : Side::Left, true, virtualMouse);

                penalties.timer += dt;
                if (penalties.timer >= 3.0f) {
                    if (!sPucks.empty()) {
                        Vector2 toBall = {
                            ball.getPosition().x - sPucks[0].getPosition().x,
                            ball.getPosition().y - sPucks[0].getPosition().y
                        };
                        float len = std::hypot(toBall.x, toBall.y);
                        if (len > 0.001f) {
                            toBall.x /= len;
                            toBall.y /= len;
                        }

                        float angleOffset = static_cast<float>(GetRandomValue(-18, 18)) * DEG2RAD;
                        float c = std::cos(angleOffset);
                        float s = std::sin(angleOffset);
                        Vector2 dir = { toBall.x * c - toBall.y * s, toBall.x * s + toBall.y * c };

                        float shotSpeed = 520.0f + getEffectiveSkill(shooterTeam) * 180.0f;
                        sPucks[0].setVelocity({ dir.x * shotSpeed, dir.y * shotSpeed });
                    }

                    penalties.timer = 0.0f;
                    penalties.subPhase = PenaltySubPhase::ShotInPlay;
                }
            }
            return;
        }

        if (penalties.subPhase == PenaltySubPhase::ShotInPlay) {
            Team& shooterTeam = (penalties.shooterSide == Side::Left) ? leftTeam : rightTeam;
            Team& keeperTeam  = (penalties.shooterSide == Side::Left) ? rightTeam : leftTeam;
            auto sPucks = shooterTeam.getPucks();
            auto kPucks = keeperTeam.getPucks();

            if (!sPucks.empty()) {
                updateMovement(sPucks[0], dt);
                pitch.handleCollision(sPucks[0], false);
                resolveCollision(sPucks[0], ball);
            }
            if (!kPucks.empty()) {
                updateMovement(kPucks[0], dt);
                pitch.handleCollision(kPucks[0], false);
                resolveCollision(kPucks[0], ball);
            }
            if (!sPucks.empty() && !kPucks.empty()) {
                resolveCollision(sPucks[0], kPucks[0]);
            }

            updateMovement(ball, dt);
            pitch.handleCollision(ball, true);

            penalties.timer += dt;

            GoalResult g = pitch.checkGoal(ball);
            if (g == GoalResult::LeftTeamScored || g == GoalResult::RightTeamScored) {
                penalties.lastKickScored = true;
                if (penalties.shooterSide == Side::Left) penalties.scoreLeft++;
                else penalties.scoreRight++;
                penalties.timer = 0.0f;
                penalties.subPhase = PenaltySubPhase::ResultPause;
            } else if ((!isAnyObjectMoving() && penalties.timer > 0.4f) || penalties.timer > 3.5f) {
                penalties.lastKickScored = false;
                penalties.timer = 0.0f;
                penalties.subPhase = PenaltySubPhase::ResultPause;
            }
            return;
        }

        if (penalties.subPhase == PenaltySubPhase::ResultPause) {
            penalties.timer += dt;
            if (penalties.timer >= 1.2f) {
                PenaltyResult res = penalties.lastKickScored ? PenaltyResult::Scored : PenaltyResult::Missed;
                if (penalties.shooterSide == Side::Left) penalties.leftKicks.push_back(res);
                else penalties.rightKicks.push_back(res);

                if (isShootoutOver()) {
                    phase = MatchPhase::Finished;
                } else {
                    penalties.shooterSide = (penalties.shooterSide == Side::Left) ? Side::Right : Side::Left;
                    penalties.subPhase = PenaltySubPhase::Prepare;
                }
            }
        }
    }

    void updateClockAndPhase() {
        if (phase == MatchPhase::RegularTime) {
            if (elapsedTime >= rules.realMatchDuration && !isAnyObjectMoving()) {
                if (scoreLeft != scoreRight || rules.allowDraw) {
                    phase = MatchPhase::Finished;
                } else {
                    phase = MatchPhase::ExtraTime;
                    elapsedTime = std::chrono::duration<float>{0.0f};
                    resetPositions();
                }
            }
        } else if (phase == MatchPhase::ExtraTime) {
            if (elapsedTime >= rules.extraTimeDuration && !isAnyObjectMoving()) {
                if (scoreLeft != scoreRight || rules.allowDraw) {
                    phase = MatchPhase::Finished;
                } else {
                    startPenaltyShootout();
                }
            }
        }
    }

public:
    Match(Team left, Team right, MatchRules rules)
        : leftTeam(std::move(left)), rightTeam(std::move(right)), rules(rules) {
        resetPositions();
    }

    bool isAnyObjectMoving() const {
        return ball.isMoving() || leftTeam.isAnyPuckMoving() || rightTeam.isAnyPuckMoving();
    }

    void startPenaltyShootout() {
        phase = MatchPhase::PenaltyShootout;
        penalties = PenaltyShootoutState{};
        penalties.shooterSide = Side::Left;
        penalties.subPhase = PenaltySubPhase::Prepare;
        setupPenaltyKickPositions();
    }

    void update(float dt, Vector2 virtualMouse) {
        if (phase == MatchPhase::Finished) return;

        if (phase == MatchPhase::Intro) {
            stateTimer += dt;
            if (stateTimer >= 7.5f) {
                stateTimer = 0.0f;
                phase = MatchPhase::RegularTime;
            }
            return;
        }

        if (phase == MatchPhase::GoalCelebration) {
            stateTimer += dt;
            updatePhysics(dt);

            if (stateTimer >= 2.5f) {
                stateTimer = 0.0f;
                resetPositions();
                currentTurn = (lastScorer == Side::Left) ? Side::Right : Side::Left;
                phase = phaseBeforeGoal;
            }
            return;
        }

        if (phase == MatchPhase::PenaltyShootout) {
            updatePenaltyShootout(dt, virtualMouse);
            return;
        }

        elapsedTime += std::chrono::duration<float>(dt);

        bool anyMoving = isAnyObjectMoving();
        PlayerControl activeControl = (currentTurn == Side::Left) ? rules.leftControl : rules.rightControl;

        if (activeControl == PlayerControl::Human) {
            Team& activeTeam = (currentTurn == Side::Left) ? leftTeam : rightTeam;
            if (aim.update(activeTeam.getPucks(), currentTurn, !anyMoving, virtualMouse)) {
                currentTurn = (currentTurn == Side::Left) ? Side::Right : Side::Left;
            }
        } else {
            Team& aiTeam = (currentTurn == Side::Left) ? leftTeam : rightTeam;
            const Team& oppTeam = (currentTurn == Side::Left) ? rightTeam : leftTeam;
            float skill = getEffectiveSkill(aiTeam);

            if (ai.update(dt, aiTeam, oppTeam, ball, pitch, currentTurn, !anyMoving, skill)) {
                currentTurn = (currentTurn == Side::Left) ? Side::Right : Side::Left;
            }
        }

        updatePhysics(dt);
        checkGoals();
        updateClockAndPhase();
    }

    void setMatchType(MatchType matchType) { type = matchType;}

    const char* getMatchType() const {
        switch (type) {
            case MatchType::QuickMatch:
                return "QUICK MATCH";
            case MatchType::GroupStage:
                return "GROUP STAGE";
            case MatchType::Quarterfinal:
                return "QUARTERFINAL";
            case MatchType::Semifinal:
                return "SEMIFINAL";
            case MatchType::Final:
                return "FINAL";
            default:
                return "UNKNOWN";
        }
    }

    const Team& getLeftTeam() const { return leftTeam; }
    const Team& getRightTeam() const { return rightTeam; }
    const Pitch& getPitch() const { return pitch; }
    const Ball& getBall() const { return ball; }
    const AimController& getAim() const { return aim; }
    std::span<const GoalEvent> getGoalEvents() const { return goals;}

    int getScoreLeft() const { return scoreLeft; }
    int getScoreRight() const { return scoreRight; }
    Side getCurrentTurn() const { return currentTurn; }
    Side getLastScorer() const { return lastScorer; }
    int getLastGoalMinute() const { return lastGoalMinute; }
    MatchPhase getPhase() const { return phase; }
    bool isFinished() const { return phase == MatchPhase::Finished; }

    const PenaltyShootoutState& getPenalties() const { return penalties; }
    bool hasPenalties() const { return !penalties.leftKicks.empty() || !penalties.rightKicks.empty(); }

    MatchResult getResult() const {
        return MatchResult{ scoreLeft, scoreRight };
    }

    int getDisplayMatchSeconds() const {
        MatchPhase activePhase = (phase == MatchPhase::GoalCelebration) ? phaseBeforeGoal : phase;

        if (activePhase == MatchPhase::Intro) {
            return 0;
        }
        if (activePhase == MatchPhase::RegularTime) {
            float progress = std::min(1.0f, elapsedTime.count() / static_cast<float>(rules.realMatchDuration.count()));
            return static_cast<int>(progress * 90.0f * 60.0f);
        }
        if (activePhase == MatchPhase::ExtraTime) {
            float progress = std::min(1.0f, elapsedTime.count() / static_cast<float>(rules.extraTimeDuration.count()));
            return (90 * 60) + static_cast<int>(progress * 30.0f * 60.0f);
        }
        return (phaseBeforeGoal == MatchPhase::ExtraTime) ? (120 * 60) : (90 * 60);
    }
};