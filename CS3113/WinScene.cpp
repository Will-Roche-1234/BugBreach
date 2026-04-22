#include "WinScene.h"

WinScene::WinScene()                                      : Scene { {0.0f}, "#000000" } {}
WinScene::WinScene(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

WinScene::~WinScene() { shutdown(); }

void WinScene::initialise()
{
    // win scene does not use gameplay objects
    mGameState.map         = nullptr;
    mGameState.nextSceneID = -1;
}

void WinScene::update(float deltaTime)
{
    // enter sends the player back to the menu
    if (IsKeyPressed(KEY_ENTER)) mGameState.nextSceneID = SCENE_MENU;
}

void WinScene::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    constexpr int TITLE_SIZE    = 60;
    constexpr int SUBTITLE_SIZE = 26;

    const char *title    = "System Secure";
    const char *subtitle = "Press Enter to return to Menu";

    int cx = (int)mOrigin.x;
    int cy = (int)mOrigin.y;

    DrawText(title,
             cx - MeasureText(title, TITLE_SIZE) / 2,
             cy - 60,
             TITLE_SIZE,
             GREEN);
    DrawText(subtitle,
             cx - MeasureText(subtitle, SUBTITLE_SIZE) / 2,
             cy + 20,
             SUBTITLE_SIZE,
             GREEN);
}

void WinScene::shutdown()
{
    // nothing on the heap
}
