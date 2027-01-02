#pragma once
#include "raylib.h"
#include "Team.hpp"
#include "MatchRenderer.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <string>

struct TeamPreset {
    std::string code;
    std::string name;
    int stars = 3;
    std::size_t rating = 75;
    char group;
    Formation defaultFormation = Formation::F1_3_1;
    Texture2D puckTex{};
    Texture2D flagLeftTex{};
    Texture2D flagRightTex{};
};

class GameAssets {
private:
    std::unordered_map<std::string, TeamPreset> teams;
    std::vector<std::string> teamCodes;

    Texture2D stadiumTex{};
    Texture2D pitchTex{};
    Texture2D ballTex{};
    Texture2D goalTex{};
    Texture2D menuBgTex{};
    Texture2D groupBgTex{};
    Texture2D euroLogoTex{};
    Texture2D trophyTex{};
    Texture2D finalBgTex{};
    ScoreboardTextures scoreboards{};
    Font mainFont{};

    Sound crowdSfx{};
    Sound goalSfx{};
    Sound drumSfx{};
    Sound whistleSfx{};
    Sound endWhistleSfx{};
    Sound introSfx{};

    static Texture2D loadTextureFiltered(const std::string& path, bool useMipmaps = true) {
        if (!FileExists(path.c_str())) return Texture2D{};
        Texture2D tex = LoadTexture(path.c_str());
        if (tex.id > 0) {
            if (useMipmaps) {
                GenTextureMipmaps(&tex);
                SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
            } else {
                SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
            }
        }
        return tex;
    }

public:
    void loadAll(const std::string& teamsJsonPath) {
        mainFont = LoadFontEx("assets/fonts/Qatar2022-Bold.otf", 64, nullptr, 0);
        SetTextureFilter(mainFont.texture, TEXTURE_FILTER_BILINEAR);

        stadiumTex  = loadTextureFiltered("assets/stadium.png", false);
        pitchTex    = loadTextureFiltered("assets/pitch.png", false);
        ballTex     = loadTextureFiltered("assets/pucks/ball.png");
        goalTex     = loadTextureFiltered("assets/goal.png");
        menuBgTex   = loadTextureFiltered("assets/menu_bg.png", false);
        groupBgTex = loadTextureFiltered("assets/groups_bg.png");
        euroLogoTex = loadTextureFiltered("assets/logo.png");
        trophyTex = loadTextureFiltered("assets/trophy.png");
        finalBgTex = loadTextureFiltered("assets/groups_bg1.png");

        scoreboards = ScoreboardTextures{
            .introCard   = groupBgTex,
            .matchHud    = loadTextureFiltered("assets/scoreboard/matchScore.png"),
            .goalBanner1 = loadTextureFiltered("assets/scoreboard/scoreboard1.png"),
            .goalBanner2 = loadTextureFiltered("assets/scoreboard/scoreboard2.png"),
            .endOverlay  = loadTextureFiltered("assets/scoreboard/endMatch.png")
        };

        crowdSfx = LoadSound("assets/audio/crowd1.wav");
        SetSoundVolume(crowdSfx, 1.0f);
        goalSfx = LoadSound("assets/audio/goal1.wav");
        SetSoundVolume(goalSfx, 0.75f);
        drumSfx = LoadSound("assets/audio/drums.wav");
        SetSoundVolume(drumSfx, 0.35f);

        whistleSfx = LoadSound("assets/audio/whistle.wav");
        endWhistleSfx = LoadSound("assets/audio/endWhistle.wav");
        introSfx = LoadSound("assets/audio/intro.wav");

        std::ifstream file(teamsJsonPath);
        if (!file.is_open()) {
            throw std::runtime_error("Could not open file");
        }

        nlohmann::json data = nlohmann::json::parse(file);
        for (const auto& item : data) {
            TeamPreset preset;
            preset.code = item.at("code").get<std::string>();
            preset.name = item.at("name").get<std::string>();
            preset.rating = item.at("rating").get<std::size_t>();

            preset.puckTex = loadTextureFiltered(item.at("puck").get<std::string>());
            preset.flagLeftTex = loadTextureFiltered(item.at("flag").get<std::string>());
            preset.flagRightTex = loadTextureFiltered(item.at("flagRight").get<std::string>());
            std::string grpStr = item.at("group").get<std::string>();
            preset.group = grpStr.empty() ? 'A' : grpStr[0];

            teamCodes.push_back(preset.code);
            teams.emplace(preset.code, std::move(preset));
        }
    }

    Team createTeam(const std::string& code, Side side, Formation formation) const {
        const auto& p = teams.at(code);
        return Team(p.name, p.code, side, p.rating, p.group, formation, p.puckTex, p.flagLeftTex, p.flagRightTex);
    }

    Team createTeam(const std::string& code, Side side) const {
        static constexpr std::array<Formation, 4> kFormations = {
            Formation::F1_2_2,
            Formation::F1_3_1,
            Formation::F1_1_1_2,
            Formation::F1_2_1_1
        };

        static thread_local std::mt19937 rng{ std::random_device{}() };
        std::uniform_int_distribution<std::size_t> dist(0, kFormations.size() - 1);

        return createTeam(code, side, kFormations[dist(rng)]);
    }

    const TeamPreset& getPreset(const std::string& code) const { return teams.at(code); }
    const std::vector<std::string>& getTeamCodes() const { return teamCodes; }

    Font getFont() const { return mainFont; }
    Texture2D getMenuBg() const { return menuBgTex; }
    Texture2D getGroupBg() const { return groupBgTex; }
    Texture2D getEuroLogo() const { return euroLogoTex; }
    Texture2D getTrophy() const { return trophyTex; }
    Texture2D getFinalBg() const { return finalBgTex; }

    MatchRenderer createMatchRenderer(int vWidth = 1280, int vHeight = 720) const {
        Audio sounds = {
            .crowd = crowdSfx,
            .goal = goalSfx,
            .drums = drumSfx,
            .whistle = whistleSfx,
            .endWhistle = endWhistleSfx,
            .intro = introSfx,
        };

        return MatchRenderer(stadiumTex, pitchTex, ballTex, goalTex, scoreboards, mainFont, sounds, vWidth, vHeight);
    }

    void unloadAll() {
        for (auto& [code, p] : teams) {
            if (p.puckTex.id > 0) UnloadTexture(p.puckTex);
            if (p.flagRightTex.id > 0 && p.flagRightTex.id != p.flagLeftTex.id) {
                UnloadTexture(p.flagRightTex);
            }
            if (p.flagLeftTex.id > 0) UnloadTexture(p.flagLeftTex);
        }
        teams.clear();
        teamCodes.clear();

        if (stadiumTex.id > 0) UnloadTexture(stadiumTex);
        if (pitchTex.id > 0) UnloadTexture(pitchTex);
        if (ballTex.id > 0) UnloadTexture(ballTex);
        if (goalTex.id > 0) UnloadTexture(goalTex);
        if (menuBgTex.id > 0) UnloadTexture(menuBgTex);
        if (groupBgTex.id > 0) UnloadTexture(groupBgTex);
        if (euroLogoTex.id > 0) UnloadTexture(euroLogoTex);
        if (trophyTex.id > 0) UnloadTexture(trophyTex);
        if (finalBgTex.id > 0) UnloadTexture(finalBgTex);
        if (scoreboards.introCard.id > 0) UnloadTexture(scoreboards.introCard);
        if (scoreboards.matchHud.id > 0) UnloadTexture(scoreboards.matchHud);
        if (scoreboards.goalBanner1.id > 0) UnloadTexture(scoreboards.goalBanner1);
        if (scoreboards.goalBanner2.id > 0) UnloadTexture(scoreboards.goalBanner2);
        if (scoreboards.endOverlay.id > 0) UnloadTexture(scoreboards.endOverlay);
        if (mainFont.texture.id > 0) UnloadFont(mainFont);
        if (crowdSfx.frameCount > 0) UnloadSound(crowdSfx);
        if (goalSfx.frameCount > 0) UnloadSound(goalSfx);
        if (drumSfx.frameCount > 0) UnloadSound(drumSfx);
        if (whistleSfx.frameCount > 0) UnloadSound(whistleSfx);
        if (endWhistleSfx.frameCount > 0) UnloadSound(endWhistleSfx);
        if (introSfx.frameCount > 0) UnloadSound(introSfx);
    }
};