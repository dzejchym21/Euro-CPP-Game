#pragma once
#include "GameAssets.hpp"
#include "Match.hpp"
#include <string>
#include <tuple>
#include <chrono>
#include <random>
#include <string_view>
#include <algorithm>
#include <array>
#include <vector>
#include <map>

enum class TournamentStage {
    GroupStage,
    QuarterFinals,
    SemiFinals,
    Final,
    Completed
};

struct Fixture {
    std::string homeCode;
    std::string awayCode;
    int homeGoals = 0;
    int awayGoals = 0;
    int homePenalties = 0;
    int awayPenalties = 0;
    bool played = false;
    bool decidedByPenalties = false;
    int matchday = 1;

    bool involves(std::string_view teamCode) const noexcept {
        return homeCode == teamCode || awayCode == teamCode;
    }

    std::string getWinnerCode() const {
        if (!played) return "";
        if (homeGoals > awayGoals) return homeCode;
        if (homeGoals < awayGoals) return awayCode;
        if (decidedByPenalties) {
            return (homePenalties > awayPenalties) ? homeCode : awayCode;
        }
        return homeCode;
    }
};

struct GroupStanding {
    std::string teamCode;
    int played = 0;
    int wins = 0;
    int draws = 0;
    int loses = 0;
    int goalsFor = 0;
    int goalsAgainst = 0;
    int points = 0;

    int goalDiff() const { return goalsFor - goalsAgainst; }
};

struct Group {
    char id = 'A';
    std::array<GroupStanding, 4> standings {};
    std::vector<Fixture> fixtures;

    void generateFixtures() {
        fixtures.clear();
        const std::string& t0 = standings[0].teamCode;
        const std::string& t1 = standings[1].teamCode;
        const std::string& t2 = standings[2].teamCode;
        const std::string& t3 = standings[3].teamCode;

        // Matchday 1
        fixtures.push_back(Fixture{ t0, t1, 0, 0, 0, 0, false, false, 1});
        fixtures.push_back(Fixture{ t2, t3, 0, 0, 0, 0, false, false, 1});

        // Matchday 2
        fixtures.push_back(Fixture{ t2, t0, 0, 0, 0, 0, false, false, 2});
        fixtures.push_back(Fixture{ t3, t1, 0, 0, 0, 0, false, false, 2});

        // Matchday3
        fixtures.push_back(Fixture{ t0, t3, 0, 0, 0, 0, false, false, 3});
        fixtures.push_back(Fixture{ t1, t2, 0, 0, 0, 0, false, false, 3});
    }

    void recalculateStandings() {
        for (auto& s : standings) {
            s.played = s.wins = s.draws = s.loses = 0;
            s.goalsFor = s.goalsAgainst = s.points = 0;
        }

        auto findRow = [&](std::string_view code) -> GroupStanding* {
            for (auto& s : standings) {
                if (s.teamCode == code) return &s;
            }
            return nullptr;
        };

        for (const auto& f : fixtures) {
            if (!f.played) continue;
            GroupStanding* home = findRow(f.homeCode);
            GroupStanding* away = findRow(f.awayCode);
            if (!home || !away) continue;

            home->played++;
            away->played++;
            home->goalsFor += f.homeGoals;
            home->goalsAgainst += f.awayGoals;
            away->goalsFor += f.awayGoals;
            away->goalsAgainst += f.homeGoals;

            if (f.homeGoals > f.awayGoals) {
                home->wins++;
                home->points += 3;
                away->loses++;
            } else if (f.homeGoals < f.awayGoals) {
                away->wins++;
                away->points += 3;
                home->loses++;
            } else {
                home->draws++;
                away->draws++;
                home->points += 1;
                away->points += 1;
            }
        }

        std::ranges::sort(standings, {}, [](const GroupStanding& s) {
            return std::tuple{ -s.points, -s.goalDiff(), -s.goalsFor, s.teamCode };
        });
    }

    std::pair<std::string, std::string> getAdvancingTeams() const {
        return { standings[0].teamCode, standings[1].teamCode };
    }
};

class Tournament {
private:
    std::string userTeamCode;
    AiDifficulty difficulty = AiDifficulty::Medium;
    TournamentStage stage = TournamentStage::GroupStage;
    int currentMatchday = 1;

    std::map<char, Group> groups;
    std::vector<Fixture> quarterFinals;
    std::vector<Fixture> semiFinals;
    Fixture finalMatch {};

    bool userEliminated = false;
    std::string championCode;

    mutable std::mt19937 rng{ std::random_device{}() };

    void advanceFromGroupStage() {
        auto [a1, a2] = groups['A'].getAdvancingTeams();
        auto [b1, b2] = groups['B'].getAdvancingTeams();
        auto [c1, c2] = groups['C'].getAdvancingTeams();
        auto [d1, d2] = groups['D'].getAdvancingTeams();

        quarterFinals = {
            Fixture{ a1, b2, 0, 0, 0, 0, false, false, 4 },
            Fixture{ b1, a2, 0, 0, 0, 0, false, false, 4 },
            Fixture{ c1, d2, 0, 0, 0, 0, false, false, 4 },
            Fixture{ d1, c2, 0, 0, 0, 0, false, false, 4 }
        };

        bool qualified = false;
        for (const auto& qf : quarterFinals) {
            if (qf.involves(userTeamCode)) {
                qualified = true;
                break;
            }
        }

        if (!qualified) {
            userEliminated = true;
        }
        stage = TournamentStage::QuarterFinals;
    }

    void advanceFromQuarterFinals() {
        semiFinals = {
            Fixture{ quarterFinals[0].getWinnerCode(), quarterFinals[2].getWinnerCode(), 0, 0, 0, 0, false, false, 5 },
            Fixture{ quarterFinals[1].getWinnerCode(), quarterFinals[3].getWinnerCode(), 0, 0, 0, 0, false, false, 5 },
        };

        bool inSemi = false;
        for (const auto& sf : semiFinals) {
            if (sf.involves(userTeamCode)) inSemi = true;
        }
        if (!inSemi) userEliminated = true;

        stage = TournamentStage::SemiFinals;
    }

    void advanceFromSemiFinals() {
        finalMatch = { semiFinals[0].getWinnerCode(), semiFinals[1].getWinnerCode(), 0, 0, 0, 0, false, false, 6 };
        if (!finalMatch.involves(userTeamCode)) userEliminated = true;
        stage = TournamentStage::Final;
    }

    void simulateFixture(Fixture& f, const GameAssets& assets, bool allowDraw) {
        if (f.played) return;

        int rHome = static_cast<int>(assets.getPreset(f.homeCode).rating);
        int rAway = static_cast<int>(assets.getPreset(f.awayCode).rating);

        double diff = (rHome - rAway) / 14.0;
        double lambdaHome = std::clamp(1.35 + diff * 0.45, 0.35, 3.4);
        double lambdaAway = std::clamp(1.25 - diff * 0.45, 0.35, 3.4);

        std::poisson_distribution<int> distHome(lambdaHome);
        std::poisson_distribution<int> distAway(lambdaAway);

        f.homeGoals = std::min(distHome(rng), 6);
        f.awayGoals = std::min(distAway(rng), 6);
        f.played = true;

        if (!allowDraw && f.homeGoals == f.awayGoals) {
            f.decidedByPenalties = true;
            std::bernoulli_distribution coin(std::clamp(0.5 + diff * 0.08, 0.25, 0.75));
            if (coin(rng)) {
                f.homeGoals += 1;
            } else {
                f.awayGoals += 1;
            }
        }
    }

public:
    void init(const GameAssets& assets, std::string_view selectedTeamCode, AiDifficulty aiDiff) {
        userTeamCode = selectedTeamCode;
        difficulty = aiDiff;
        stage = TournamentStage::GroupStage;
        currentMatchday = 1;
        userEliminated = false;
        championCode.clear();

        groups.clear();
        quarterFinals.clear();
        semiFinals.clear();

        std::map<char, int> slotCounter = { {'A', 0}, {'B', 0}, {'C', 0}, {'D', 0} };
        for (char g : {'A', 'B', 'C', 'D'}) {
            groups[g].id = g;
        }

        for (const auto& code : assets.getTeamCodes()) {
            const auto& preset = assets.getPreset(code);
            char g = preset.group;
            int idx = slotCounter[g];
            if (idx < 4) {
                groups[g].standings[idx].teamCode = code;
                slotCounter[g]++;
            }
        }

        for (auto& [id, grp] : groups) {
            grp.generateFixtures();
            // grp.recalculateStandings();
        }
    }

    const Fixture* getNextUserFixture() const {
        if (userEliminated || stage == TournamentStage::Completed) return nullptr;

        if (stage == TournamentStage::GroupStage) {
            for (const auto& [id, grp] : groups) {
                for (const auto& f : grp.fixtures) {
                    if (!f.played && f.matchday == currentMatchday && f.involves(userTeamCode)) {
                        return &f;
                    }
                }
            }
        } else if (stage == TournamentStage::QuarterFinals) {
            for (const auto& qf : quarterFinals) {
                if (!qf.played && qf.involves(userTeamCode)) return &qf;
            }
        } else if (stage == TournamentStage::SemiFinals) {
            for (const auto& sf : semiFinals) {
                if (!sf.played && sf.involves(userTeamCode)) return &sf;
            }
        } else if (stage == TournamentStage::Final) {
            if (!finalMatch.played && finalMatch.involves(userTeamCode)) return &finalMatch;
        }

        return nullptr;
    }

    Match createUserMatch(const GameAssets& assets, Formation userFormation, int halfDurationSeconds = 90) const {
        const Fixture* next = getNextUserFixture();
        bool userIsHome = (next->homeCode == userTeamCode);

        Team leftTeam = userIsHome
            ? assets.createTeam(next->homeCode, Side::Left, userFormation)
            : assets.createTeam(next->homeCode, Side::Left);

        Team rightTeam = userIsHome
            ? assets.createTeam(next->awayCode, Side::Right)
            : assets.createTeam(next->awayCode, Side::Right, userFormation);

        bool isKnockout = (stage != TournamentStage::GroupStage);

        MatchRules rules = {
            .allowDraw = !isKnockout,
            .realMatchDuration = std::chrono::seconds(halfDurationSeconds),
            .extraTimeDuration = std::chrono::seconds(std::max(30, halfDurationSeconds / 3)),
            .leftControl = userIsHome ? PlayerControl::Human : PlayerControl::AI,
            .rightControl = !userIsHome ? PlayerControl::Human : PlayerControl::AI,
            .aiDifficulty = difficulty
        };

        return Match(std::move(leftTeam), std::move(rightTeam), rules);
    }

    void recordUserMatchResult(int homeGoals, int awayGoals, const GameAssets& assets, bool pen = false, int homePens = 0, int awayPens = 0) {
        if (stage == TournamentStage::GroupStage) {
            for (auto& [id, grp] : groups) {
                for (auto& f : grp.fixtures) {
                    if (!f.played && f.matchday == currentMatchday) {
                        if (f.involves(userTeamCode)) {
                            f.homeGoals = homeGoals;
                            f.awayGoals = awayGoals;
                            f.played = true;
                        } else {
                            simulateFixture(f, assets, true);
                        }
                    }
                }
                grp.recalculateStandings();
            }

            if (currentMatchday < 3) {
                currentMatchday++;
            } else {
                advanceFromGroupStage();
            }
        } else if (stage == TournamentStage::QuarterFinals) {
            for (auto& qf : quarterFinals) {
                if (!qf.played) {
                    if (qf.involves(userTeamCode)) {
                        qf.homeGoals = homeGoals;
                        qf.awayGoals = awayGoals;
                        if (pen) {
                            qf.homePenalties = homePens;
                            qf.awayPenalties = awayPens;
                            qf.decidedByPenalties = true;
                        }
                        qf.played = true;
                    } else {
                        simulateFixture(qf, assets, false);
                    }
                }
            }
            advanceFromQuarterFinals();
        } else if (stage == TournamentStage::SemiFinals) {
            for (auto& sf : semiFinals) {
                if (!sf.played) {
                    if (sf.involves(userTeamCode)) {
                        sf.homeGoals = homeGoals;
                        sf.awayGoals = awayGoals;
                        if (pen) {
                            sf.homePenalties = homePens;
                            sf.awayPenalties = awayPens;
                            sf.decidedByPenalties = true;
                        }
                        sf.played = true;
                    } else {
                        simulateFixture(sf, assets, false);
                    }
                }
            }
            advanceFromSemiFinals();
        } else if (stage == TournamentStage::Final) {
            finalMatch.homeGoals = homeGoals;
            finalMatch.awayGoals = awayGoals;
            if (pen) {
                finalMatch.homePenalties = homePens;
                finalMatch.awayPenalties = awayPens;
                finalMatch.decidedByPenalties = true;
            }
            finalMatch.played = true;
            championCode = finalMatch.getWinnerCode();
            stage = TournamentStage::Completed;
        }
    }

    void simulateRemainingTournament(const GameAssets& assets) {
        while (stage != TournamentStage::Completed) {
            if (stage == TournamentStage::GroupStage) {
                for (auto& [id, grp] : groups) {
                    for (auto& f : grp.fixtures) {
                        if (!f.played && f.matchday == currentMatchday) {
                            simulateFixture(f, assets, true);
                        }
                    }
                    grp.recalculateStandings();
                }
                if (currentMatchday < 3) currentMatchday++;
                else advanceFromGroupStage();
            } else if (stage == TournamentStage::QuarterFinals) {
                for (auto& f : quarterFinals) simulateFixture(f, assets, false);
                advanceFromQuarterFinals();
            } else if (stage == TournamentStage::SemiFinals) {
                for (auto& f : semiFinals) simulateFixture(f, assets, false);
                advanceFromSemiFinals();
            } else if (stage == TournamentStage::Final) {
                simulateFixture(finalMatch, assets, false);
                championCode = finalMatch.getWinnerCode();
                stage = TournamentStage::Completed;
            }
        }
    }

    MatchType getTournamentMatchType() const {
        switch (stage) {
            case TournamentStage::GroupStage: return MatchType::GroupStage;
            case TournamentStage::QuarterFinals: return MatchType::Quarterfinal;
            case TournamentStage::SemiFinals: return MatchType::Semifinal;
            case TournamentStage::Final: return MatchType::Final;
            default: return MatchType::QuickMatch;
        }
    }

    const std::string& getUserTeamCode() const { return userTeamCode; }
    TournamentStage getStage() const { return stage; }
    int getCurrentMatchday() const { return currentMatchday; }
    bool isUserEliminated() const { return userEliminated; }
    const std::string& getChampionCode() const { return championCode; }

    const Group& getGroup(char id) const { return groups.at(id); }
    const Group& getUserGroup(const GameAssets& assets) const {
        return groups.at(assets.getPreset(userTeamCode).group);
    }
    const std::vector<Fixture>& getQuarterFinals() const { return quarterFinals; }
    const std::vector<Fixture>& getSemiFinals() const { return semiFinals; }
    const Fixture& getFinalMatch() const { return finalMatch; }
};
