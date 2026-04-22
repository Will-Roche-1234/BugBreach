#include "Menu.h"

Menu::Menu() : Scene{{0.0f}, "#000000"} {}
Menu::Menu(Vector2 origin, const char *bgHexCode) : Scene{origin, bgHexCode} {}

Menu::~Menu() { shutdown(); }

void Menu::initialise() {
  // menu does not use gameplay objects
  mGameState.map = nullptr;
  mGameState.nextSceneID = -1;
}

void Menu::processInput() {
  // enter starts the first level
  if (IsKeyPressed(KEY_ENTER))
    mGameState.nextSceneID = SCENE_LEVELA;
}

void Menu::update(float deltaTime) {
  // input is handled in processInput
  (void)deltaTime;
}

void Menu::render() {
  ClearBackground(ColorFromHex(mBGColourHexCode));

  constexpr int TITLE_SIZE    = 60;
  constexpr int SUBTITLE_SIZE = 28;
  constexpr int SECTION_SIZE  = 20;
  constexpr int DESC_SIZE     = 15;
  constexpr int LINE_STEP     = 21;  // DESC_SIZE + 6px gap
  constexpr int HEADER_OFFSET = 26;  // gap from section header to first desc line

  int screenCX = (int)mOrigin.x;

  // title + subtitle centred at the top
  constexpr int TITLE_Y    = 56;
  constexpr int SUBTITLE_Y = 130;

  DrawText("Bug Breach",
           screenCX - MeasureText("Bug Breach", TITLE_SIZE) / 2,
           TITLE_Y, TITLE_SIZE, GREEN);

  DrawText("Press Enter to Start",
           screenCX - MeasureText("Press Enter to Start", SUBTITLE_SIZE) / 2,
           SUBTITLE_Y, SUBTITLE_SIZE, GREEN);

  // three cols
  constexpr int COL_Y    = 196;
  constexpr int LEFT_X   =  60;
  constexpr int MID_X    = 355;
  constexpr int RIGHT_X  = 660;

  // --- Build Defenses ---
  DrawText("Build Defenses", LEFT_X, COL_Y, SECTION_SIZE, DARKGREEN);
  DrawText("1: Firewall ($50)",          LEFT_X, COL_Y + HEADER_OFFSET,              DESC_SIZE, ORANGE);
  DrawText("   Rapid-fire, short range", LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP,  DESC_SIZE, ORANGE);
  DrawText("2: Encryption ($75)",        LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*2, DESC_SIZE, SKYBLUE);
  DrawText("   High damage, slow fire",  LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*3, DESC_SIZE, SKYBLUE);
  DrawText("3: Scanner ($50)",           LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*4, DESC_SIZE, WHITE);
  DrawText("   Targets viruses only",    LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*5, DESC_SIZE, WHITE);
  DrawText("Left click tile to place",   LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*7, DESC_SIZE, GREEN);
  DrawText("Right click: SD cannon",     LEFT_X, COL_Y + HEADER_OFFSET + LINE_STEP*8, DESC_SIZE, GREEN);

  // --- Wave Controls ---
  DrawText("Wave Controls", MID_X, COL_Y, SECTION_SIZE, DARKGREEN);
  DrawText("Enter to start each wave",   MID_X, COL_Y + HEADER_OFFSET,              DESC_SIZE, GREEN);
  DrawText("Destroy all enemies to",     MID_X, COL_Y + HEADER_OFFSET + LINE_STEP,  DESC_SIZE, GREEN);
  DrawText("advance to the next wave",   MID_X, COL_Y + HEADER_OFFSET + LINE_STEP*2, DESC_SIZE, GREEN);
  DrawText("Stop enemies reaching",      MID_X, COL_Y + HEADER_OFFSET + LINE_STEP*4, DESC_SIZE, GREEN);
  DrawText("the PC (costs HP each hit)", MID_X, COL_Y + HEADER_OFFSET + LINE_STEP*5, DESC_SIZE, GREEN);
  DrawText("Viruses target the heart!!", MID_X, COL_Y + HEADER_OFFSET + LINE_STEP*7, DESC_SIZE, RED);
  DrawText("Use Scanners to stop them",MID_X, COL_Y + HEADER_OFFSET + LINE_STEP*8, DESC_SIZE, WHITE);

  // --- Hacker Duel ---
  DrawText("Hacker Duel", RIGHT_X, COL_Y, SECTION_SIZE, DARKGREEN);
  DrawText("Click hacker to intercept",  RIGHT_X, COL_Y + HEADER_OFFSET,              DESC_SIZE, GREEN);
  DrawText("Up/Down arrows: move line",   RIGHT_X, COL_Y + HEADER_OFFSET + LINE_STEP,  DESC_SIZE, GREEN);
  DrawText("Enter: pick up a line",      RIGHT_X, COL_Y + HEADER_OFFSET + LINE_STEP*2, DESC_SIZE, GREEN);
  DrawText("Enter again: drop it",       RIGHT_X, COL_Y + HEADER_OFFSET + LINE_STEP*3, DESC_SIZE, GREEN);
  DrawText("Sort the code in time",      RIGHT_X, COL_Y + HEADER_OFFSET + LINE_STEP*4, DESC_SIZE, GREEN);
  DrawText("(time limit per level)",     RIGHT_X, COL_Y + HEADER_OFFSET + LINE_STEP*5, DESC_SIZE, DARKGREEN);
}

void Menu::shutdown() {
  // nothing on the heap
}
