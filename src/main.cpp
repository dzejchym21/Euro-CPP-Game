#include "raylib.h"
#include "Match.hpp"
#include "MatchRenderer.hpp"
#include <algorithm>

int main() {
    const int virtualWidth = 1280;
    const int virtualHeight = 720;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(virtualWidth, virtualHeight, "Euro Ball");
    SetTargetFPS(60);

    RenderTexture2D target = LoadRenderTexture(virtualWidth, virtualHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    Font euroFont = LoadFont("assets/fonts/Qatar2022-Bold.otf");
    Texture2D pitchTex = LoadTexture("assets/pitch.png");
    SetTextureFilter(pitchTex, TEXTURE_FILTER_BILINEAR);

    Texture2D puckTex1 = LoadTexture("assets/pucks/pol.png");
    SetTextureFilter(puckTex1, TEXTURE_FILTER_BILINEAR);
    Texture2D puckTex2 = LoadTexture("assets/pucks/cze.png");
    GenTextureMipmaps(&puckTex2);
    SetTextureFilter(puckTex2, TEXTURE_FILTER_TRILINEAR);
    // SetTextureFilter(puckTex2, TEXTURE_FILTER_BILINEAR);
    Texture2D flagTex1 = LoadTexture("assets/flags/poland.png");
    SetTextureFilter(flagTex1, TEXTURE_FILTER_BILINEAR);
    Texture2D flagTex2 = LoadTexture("assets/flags/cechia.png");
    GenTextureMipmaps(&flagTex2);
    SetTextureFilter(flagTex2, TEXTURE_FILTER_TRILINEAR);
    // SetTextureFilter(flagTex2, TEXTURE_FILTER_BILINEAR);
    Texture2D ballTex = LoadTexture("assets/pucks/ball.png");
    GenTextureMipmaps(&ballTex);
    SetTextureFilter(ballTex, TEXTURE_FILTER_TRILINEAR);

    Texture2D scoreBoard = LoadTexture("assets/scoreboard/matchScore.png");
    SetTextureFilter(scoreBoard, TEXTURE_FILTER_BILINEAR);
    Texture2D goalBanner1 = LoadTexture("assets/scoreboard/scoreboard1.png");
    SetTextureFilter(goalBanner1, TEXTURE_FILTER_BILINEAR);
    Texture2D goalBanner2 = LoadTexture("assets/scoreboard/scoreboard2.png");
    SetTextureFilter(goalBanner2, TEXTURE_FILTER_BILINEAR);


    Texture2D stadiumTex = LoadTexture("assets/stadium.png");
    SetTextureFilter(stadiumTex, TEXTURE_FILTER_BILINEAR);
    Texture2D goalTex = LoadTexture("assets/goal.png");
    SetTextureFilter(goalTex, TEXTURE_FILTER_BILINEAR);

    Team leftTeam("Poland", "POL", Side::Left, 72, Formation::F1_2_1_1, puckTex1, flagTex1);
    Team rightTeam("Czech Republic", "CZE", Side::Right, 76, Formation::F1_2_2, puckTex2, flagTex2);

    ScoreboardTextures textures = {
        .matchHud = scoreBoard,
        .goalBanner1 = goalBanner1,
        .goalBanner2 = goalBanner2,
    };

    MatchRules rules{
        .allowDraw = true,
        .realMatchDuration = std::chrono::seconds(180),
        .extraTimeDuration = std::chrono::seconds(60),
        .leftControl = PlayerControl::Human,
        .rightControl = PlayerControl::AI,
        .aiDifficulty = AiDifficulty::Hard
    };
    Match match(std::move(leftTeam), std::move(rightTeam), rules);
    MatchRenderer renderer(stadiumTex, pitchTex, ballTex, goalTex, textures, euroFont, virtualWidth, virtualHeight);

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

        Rectangle srcRec = { 0.0f, 0.0f, (float)target.texture.width, -(float)target.texture.height };
        Rectangle dstRec = { offsetX, offsetY, virtualWidth * scale, virtualHeight * scale };
        DrawTexturePro(target.texture, srcRec, dstRec, { 0.0f, 0.0f }, 0.0f, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(target);
    UnloadFont(euroFont);
    UnloadTexture(pitchTex);
    UnloadTexture(puckTex1);
    UnloadTexture(puckTex2);
    CloseWindow();
    return 0;
}