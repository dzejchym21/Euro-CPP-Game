#include "raylib.h"
#include "GameAssets.hpp"
#include "Match.hpp"
#include "MatchRenderer.hpp"
#include "QuickMatchSetupScreen.hpp"
#include "TournamentSelectScreen.hpp"
#include "TournamentHubScreen.hpp"
#include "Tournament.hpp"
#include <algorithm>
#include <optional>

enum class GameState {
    QuickMatchSetup,
    Penalties,
    TournamentSelect,
    TournamentHub,
    Playing,
    TEST
};

int main() {
    const int virtualWidth = 1280;
    const int virtualHeight = 720;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(virtualWidth, virtualHeight, "Euro Ball");
    SetTargetFPS(60);
    SetAudioStreamBufferSizeDefault(8192);
    InitAudioDevice();

    RenderTexture2D target = LoadRenderTexture(virtualWidth, virtualHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    GameAssets assets;
    assets.loadAll("assets/teams.json");

    MatchRenderer renderer = assets.createMatchRenderer(virtualWidth, virtualHeight);
    QuickMatchSetupScreen setupScreen;
    setupScreen.syncInitialFormations(assets);

    Tournament tournament;
    TournamentSelectScreen tourSelectScreen;
    TournamentHubScreen tourHub;

    GameState state = GameState::TournamentSelect;
    std::optional<Match> currentMatch;
    bool inTournamentMatch = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        float scale = std::min(
            static_cast<float>(GetScreenWidth()) / virtualWidth,
            static_cast<float>(GetScreenHeight()) / virtualHeight
        );
        float offsetX = (GetScreenWidth() - (virtualWidth * scale)) * 0.5f;
        float offsetY = (GetScreenHeight() - (virtualHeight * scale)) * 0.5f;

        Vector2 virtualMouse = {
            (GetMousePosition().x - offsetX) / scale,
            (GetMousePosition().y - offsetY) / scale
        };

        BeginTextureMode(target);
        ClearBackground(BLACK);

        if (state == GameState::Penalties) {
            inTournamentMatch = false;
            currentMatch.emplace(setupScreen.buildMatch(assets, true));
            currentMatch->startPenaltyShootout();
            renderer.reset();
            state = GameState::Playing;
        } else if (state == GameState::QuickMatchSetup) {
            SetupAction action = setupScreen.updateAndDraw(assets, virtualMouse, virtualWidth, virtualHeight);

            if (action == SetupAction::StartMatch) {
                inTournamentMatch = false;
                currentMatch.emplace(setupScreen.buildMatch(assets));
                renderer.reset();
                state = GameState::Playing;
            }
        } else if (state == GameState::TournamentSelect) {
            TournamentSelectAction action = tourSelectScreen.updateAndDraw(assets, virtualMouse, virtualWidth, virtualHeight);
            if (action == TournamentSelectAction::StartTournament) {
                tournament.init(assets, tourSelectScreen.getSelectedTeamCode(assets), tourSelectScreen.getSelectedDifficulty());
                tourHub.syncToUserGroup(assets, tournament);
                state = GameState::TournamentHub;
            } else if (action == TournamentSelectAction::Back) {
                // Tu bedzie MENU!!!!
                state = GameState::QuickMatchSetup;
            }
        } else if (state == GameState::TournamentHub) {
            HubAction action = tourHub.updateAndDraw(assets, tournament, virtualMouse);
            if (action == HubAction::BackToMenu) {
                state = GameState::TournamentSelect;
            } else if (action == HubAction::PlayNextMatch) {
                inTournamentMatch = true;
                currentMatch.emplace(tournament.createUserMatch(
                        assets,
                        tourHub.getSelectedFormation(),
                        tourHub.getSelectedDurationSeconds()
                        ));
                currentMatch->setMatchType(tournament.getTournamentMatchType());
                renderer.reset();
                state = GameState::Playing;
            } else if (action == HubAction::SimulateRest) {
                tournament.simulateRemainingTournament(assets);
            }

        }   else if (currentMatch.has_value()) {
            currentMatch->update(dt, virtualMouse);
            renderer.update(dt, *currentMatch);
            renderer.draw(*currentMatch);

            if (currentMatch->getPhase() == MatchPhase::Finished) {
                const char* hint = "PRESS SPACE TO CONTINUE";
                Vector2 hintSize = MeasureTextEx(assets.getFont(), hint, 22.0f, 2.0f);
                DrawTextEx(assets.getFont(), hint,
                           { (virtualWidth - hintSize.x) * 0.5f, 665.0f },
                           22.0f, 2.0f, Fade(WHITE, 0.85f));

                if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
                    renderer.reset();
                    if (inTournamentMatch) {
                        tournament.recordUserMatchResult(
                            currentMatch->getScoreLeft(),
                            currentMatch->getScoreRight(),
                            assets,
                            currentMatch->hasPenalties(),
                            currentMatch->getPenalties().scoreLeft,
                            currentMatch->getPenalties().scoreRight
                        );
                        tourHub.syncToUserGroup(assets, tournament);
                        state = GameState::TournamentHub;
                    } else {
                        state = GameState::QuickMatchSetup;
                    }
                    currentMatch.reset();
                }
            }
        }

        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);
        Rectangle srcRec = { 0.0f, 0.0f, static_cast<float>(target.texture.width), -static_cast<float>(target.texture.height) };
        Rectangle dstRec = { offsetX, offsetY, virtualWidth * scale, virtualHeight * scale };
        DrawTexturePro(target.texture, srcRec, dstRec, { 0.0f, 0.0f }, 0.0f, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(target);
    assets.unloadAll();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}