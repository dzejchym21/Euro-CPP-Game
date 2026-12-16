#pragma once
#include "GameAssets.hpp"
#include "Match.hpp"
#include <string>
#include <tuple>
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
    int homeGoals;
    int awayGoals;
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
        fixtures.push_back(Fixture{ t0, t1, 0, 0, false, false, 1});
        fixtures.push_back(Fixture{ t2, t3, 0, 0, false, false, 1});

        // Matchday 2
        fixtures.push_back(Fixture{ t2, t0, 0, 0, false, false, 2});
        fixtures.push_back(Fixture{ t3, t1, 0, 0, false, false, 2});

        // Matchday3
        fixtures.push_back(Fixture{ t0, t3, 0, 0, false, false, 3});
        fixtures.push_back(Fixture{ t1, t2, 0, 0, false, false, 3});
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
    Fixture finalMatch;

    bool userEliminated = false;
    std::string championCode;

    mutable std::mt19937 rng{ std::random_device{}() };

    //TODO:
    void simulateFixture();

    void advanceFromGroupStage() {
        auto [a1, a2] = groups['A'].getAdvancingTeams();
        auto [b1, b2] = groups['B'].getAdvancingTeams();
        auto [c1, c2] = groups['C'].getAdvancingTeams();
        auto [d1, d2] = groups['D'].getAdvancingTeams();

        quarterFinals = {
            Fixture{ a1, b2, 0, 0, false, false, 4 },
            Fixture{ b1, a2, 0, 0, false, false, 4 },
            Fixture{ c1, d2, 0, 0, false, false, 4 },
            Fixture{ d1, c2, 0, 0, false, false, 4 }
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
            Fixture{ quarterFinals[0].getWinnerCode(), quarterFinals[2].getWinnerCode(), 0, 0, false, false, 5 },
            Fixture{ quarterFinals[1].getWinnerCode(), quarterFinals[3].getWinnerCode(), 0, 0, false, false, 5 },
        };

        bool inSemi = false;
        for (const auto& sf : semiFinals) {
            if (sf.involves(userTeamCode)) inSemi = true;
        }
        if (!inSemi) userEliminated = true;

        stage = TournamentStage::SemiFinals;
    }

    void advanceFromSemiFinals() {
        finalMatch = { semiFinals[0].getWinnerCode(), semiFinals[1].getWinnerCode(), 0, 0, false, false, 6 };
        if (!finalMatch.involves(userTeamCode)) userEliminated = true;
        stage = TournamentStage::Final;
    }
};
