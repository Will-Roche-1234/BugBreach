#include "LoseScene.h"

LoseScene::LoseScene()                                      : Scene { {0.0f}, "#000000" } {}
LoseScene::LoseScene(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

LoseScene::~LoseScene() { shutdown(); }

void LoseScene::initialise()
{
    // lose scene does not use gameplay objects
    mGameState.map         = nullptr;
    mGameState.nextSceneID = -1;
}

void LoseScene::update(float deltaTime)
{
    // enter sends the player back to the menu
    if (IsKeyPressed(KEY_ENTER)) mGameState.nextSceneID = SCENE_MENU;
}

void LoseScene::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    constexpr int TITLE_SIZE    = 60;
    constexpr int SUBTITLE_SIZE = 26;

    const char *title    = "System Compromised";
    const char *subtitle = "Press Enter to return to Menu";

    int cx = (int)mOrigin.x;
    int cy = (int)mOrigin.y;

    DrawText(title,
             cx - MeasureText(title, TITLE_SIZE) / 2,
             cy - 60,
             TITLE_SIZE,
             RED);
    DrawText(subtitle,
             cx - MeasureText(subtitle, SUBTITLE_SIZE) / 2,
             cy + 20,
             SUBTITLE_SIZE,
             RED);
}

void LoseScene::shutdown()
{
    // nothing on the heap
}
