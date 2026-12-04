#include "raylib.h"
#include "GameAssets.hpp"
#include "Match.hpp"
#include "MatchRenderer.hpp"
#include <algorithm>
#include <chrono>

int main() {
    const int virtualWidth = 1280;
    const int virtualHeight = 720;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(virtualWidth, virtualHeight, "Euro Ball");
    SetTargetFPS(60);

    RenderTexture2D target = LoadRenderTexture(virtualWidth, virtualHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    GameAssets assets;
    assets.loadAll("assets/teams.json");

    Team leftTeam  = assets.createTeam("NED", Side::Left, Formation::F1_2_2);
    Team rightTeam = assets.createTeam("GER", Side::Right, Formation::F1_3_1);

    MatchRules rules{
        .allowDraw = true,
        .realMatchDuration = std::chrono::seconds(180),
        .extraTimeDuration = std::chrono::seconds(60),
        .leftControl = PlayerControl::Human,
        .rightControl = PlayerControl::AI,
        .aiDifficulty = AiDifficulty::Hard
    };

    Match match(std::move(leftTeam), std::move(rightTeam), rules);
    MatchRenderer renderer = assets.createMatchRenderer(virtualWidth, virtualHeight);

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

        match.update(dt, virtualMouse);
        renderer.update(dt, match);

        BeginTextureMode(target);
        ClearBackground(BLACK);
        renderer.draw(match);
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
    CloseWindow();
    return 0;
}