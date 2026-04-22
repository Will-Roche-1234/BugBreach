/**
* Author: Will Roche
* Assignment: Student's Choice (Bug Breach)
* Date due: 4/24/26, 2:00pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "CS3113/Menu.h"
#include "CS3113/LevelA.h"
#include "CS3113/LevelB.h"
#include "CS3113/LevelC.h"
#include "CS3113/LoseScene.h"
#include "CS3113/WinScene.h"
#include "CS3113/ShaderProgram.h"

// game constants
constexpr int   FPS              = 120,
                NUMBER_OF_LEVELS = 6;

// screen center
constexpr Vector2 ORIGIN = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };

constexpr float FIXED_TIMESTEP    = 1.0f / 60.0f;
constexpr float PC_FLASH_DURATION = 0.08f;
constexpr int   MAX_SHADER_LIGHTS = 8;

// app + delta time
AppStatus gAppStatus       = RUNNING;
float     gPreviousTicks   = 0.0f,
          gTimeAccumulator = 0.0f;

// general state
int       gCurrentLevelIndex = SCENE_MENU;
TowerType gSelectedTower     = FIREWALL_T;

// shared effects + ui textures
Sound         gWinSound        = {};
Sound         gLoseSound       = {};
ShaderProgram gFXShader;
float         gPcFlashTimer    = 0.0f;
Texture2D     gHealthBarTexture = {};
Texture2D     gLoadingPopupTexture = {};
Texture2D     gVictoryPopupTexture = {};

// current scene + scene list
Scene              *gCurrentScene = nullptr;
std::vector<Scene*> gLevels       = {};

// scene objects
Menu      *gMenu      = nullptr;
LevelA    *gLevelA    = nullptr;
LevelB    *gLevelB    = nullptr;
LevelC    *gLevelC    = nullptr;
LoseScene *gLoseScene = nullptr;
WinScene  *gWinScene  = nullptr;

// function declarations
void switchToScene(Scene *scene);
void transitionToScene(int nextSceneID);
void initialise();
void processInput();
void update();
void render();
void shutdown();

bool shouldShowLoadingPopup(int nextSceneID);
const char *loadingDestinationLabel(int nextSceneID);
void drawLoadingPopup(int nextSceneID);
void renderFrame(int loadingSceneID = -1);

void switchToScene(Scene *scene)
{
    // clean up the old scene before loading the next one
    if (gCurrentScene != nullptr && gCurrentScene != scene)
    {
        gCurrentScene->shutdown();
    }

    // remember which scene index we switched into
    for (int i = 0; i < (int)gLevels.size(); i++)
    {
        if (gLevels[i] == scene)
        {
            gCurrentLevelIndex = i;
            break;
        }
    }

    // reset tower selection when going back to menu
    if (scene == gMenu)
    {
        gSelectedTower = FIREWALL_T;
    }

    gCurrentScene = scene;
    gCurrentScene->initialise();
}

bool shouldShowLoadingPopup(int nextSceneID)
{
    // only show loading between gameplay levels
    return nextSceneID >= SCENE_LEVELA &&
           nextSceneID <= SCENE_LEVELC &&
           nextSceneID != gCurrentLevelIndex;
}

const char *loadingDestinationLabel(int nextSceneID)
{
    //The level that the loading screen shows (works for all levels)
    switch (nextSceneID)
    {
        case SCENE_LEVELA: return "Level 1";
        case SCENE_LEVELB: return "Level 2";
        case SCENE_LEVELC: return "Level 3";
        default:           return "Next Level";
    }
}

void drawLoadingPopup(int nextSceneID)
{
    // size the popup around its text, same across all levels
    const char *title = "Loading";
    const char *destination = loadingDestinationLabel(nextSceneID);
    const char *subtitle = "Initializing scene assets...";

    int titleWidth = MeasureText(title, 40);
    int destinationWidth = MeasureText(destination, 28);
    int subtitleWidth = MeasureText(subtitle, 20);
    int widestText = titleWidth;
    if (destinationWidth > widestText) widestText = destinationWidth;
    if (subtitleWidth > widestText) widestText = subtitleWidth;

    float panelW = (float)(widestText + 200);
    if (panelW < 500.0f) panelW = 500.0f;
    if (panelW > 760.0f) panelW = 760.0f;

    float panelH = panelW * ((float)gLoadingPopupTexture.height / (float)gLoadingPopupTexture.width);
    int panelX = (SCREEN_WIDTH - (int)panelW) / 2;
    int panelY = (SCREEN_HEIGHT - (int)panelH) / 2 - 12;

    Rectangle src = { 0.0f, 0.0f, (float)gLoadingPopupTexture.width, (float)gLoadingPopupTexture.height };
    Rectangle dst = { (float)panelX, (float)panelY, panelW, panelH };
    DrawTexturePro(gLoadingPopupTexture, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);

    DrawText(title,
             panelX + ((int)panelW - titleWidth) / 2,
             panelY + 28,
             40,
             WHITE);

    DrawText(destination,
             panelX + ((int)panelW - destinationWidth) / 2,
             panelY + 84,
             28,
             SKYBLUE);

    DrawText(subtitle,
             panelX + ((int)panelW - subtitleWidth) / 2,
             panelY + (int)panelH - 42,
             20,
             LIGHTGRAY);
}

void renderFrame(int loadingSceneID)
{
    BeginDrawing();

    // Gather every active shader flash before rendering. Each array slot represents
    // one light's color, strength, and world position (like where it is on the map)
    int lightCount = 0;
    int lightModes[MAX_SHADER_LIGHTS] = {};
    float lightStrengths[MAX_SHADER_LIGHTS] = {};
    Vector2 lightPositions[MAX_SHADER_LIGHTS] = {};

    if (gCurrentLevelIndex >= SCENE_LEVELA && gCurrentLevelIndex <= SCENE_LEVELC) {
        GameState *state = gCurrentScene->getStatePtr();

        if (gPcFlashTimer > 0.0f && state->pcCannonPos.x != 0.0f && lightCount < MAX_SHADER_LIGHTS) {
            lightModes[lightCount] = 1;
            lightStrengths[lightCount] = gPcFlashTimer / PC_FLASH_DURATION;
            lightPositions[lightCount] = state->pcCannonPos;
            lightCount++;
        }

        if (state->hacker != nullptr && state->hacker->isActive() && lightCount < MAX_SHADER_LIGHTS) {
            Vector2 hackerPosition = state->hacker->getPosition();
            lightModes[lightCount] = 5;
            lightStrengths[lightCount] = 0.75f;
            lightPositions[lightCount] = { hackerPosition.x, hackerPosition.y + 8.0f };
            lightCount++;
        }
        //flash shows before and after the shot goes off so it doesnt just flash for one frame
        const float preShotWindow  = 0.18f;
        const float postShotWindow = 0.24f;

        for (int i = 0; i < state->towerCount; i++) {
            Entity &tower = state->towers[i];
            if (!tower.isActive()) {
                continue;
            }

            float timer = tower.getFireTimer();
            float cooldown = tower.getFireCooldown();
            bool justShot = timer <= postShotWindow;
            bool aboutToShoot = (cooldown > timer) && ((cooldown - timer) <= preShotWindow);

            if ((justShot || aboutToShoot) && lightCount < MAX_SHADER_LIGHTS) {
                int mode = 2;
                if (tower.getTowerKind() == ENCRYPTION_T) {
                    mode = 3;
                }
                else if (tower.getTowerKind() == SCANNER_T) {
                    mode = 4;
                }

                lightModes[lightCount] = mode;
                if (justShot) {
                    lightStrengths[lightCount] = 0.90f;
                }
                else {
                    lightStrengths[lightCount] = 0.60f;
                }
                lightPositions[lightCount] = tower.getPosition();
                lightCount++;
            }
        }
    }

    //send all light slots since shader checks based on lightcount (so doesn't matter if we send empty)
    gFXShader.setInt("lightCount", lightCount);
    gFXShader.setInt("lightModes[0]", lightModes[0]);
    gFXShader.setInt("lightModes[1]", lightModes[1]);
    gFXShader.setInt("lightModes[2]", lightModes[2]);
    gFXShader.setInt("lightModes[3]", lightModes[3]);
    gFXShader.setInt("lightModes[4]", lightModes[4]);
    gFXShader.setInt("lightModes[5]", lightModes[5]);
    gFXShader.setInt("lightModes[6]", lightModes[6]);
    gFXShader.setInt("lightModes[7]", lightModes[7]);
    gFXShader.setFloat("lightStrengths[0]", lightStrengths[0]);
    gFXShader.setFloat("lightStrengths[1]", lightStrengths[1]);
    gFXShader.setFloat("lightStrengths[2]", lightStrengths[2]);
    gFXShader.setFloat("lightStrengths[3]", lightStrengths[3]);
    gFXShader.setFloat("lightStrengths[4]", lightStrengths[4]);
    gFXShader.setFloat("lightStrengths[5]", lightStrengths[5]);
    gFXShader.setFloat("lightStrengths[6]", lightStrengths[6]);
    gFXShader.setFloat("lightStrengths[7]", lightStrengths[7]);
    gFXShader.setVector2("lightPositions[0]", lightPositions[0]);
    gFXShader.setVector2("lightPositions[1]", lightPositions[1]);
    gFXShader.setVector2("lightPositions[2]", lightPositions[2]);
    gFXShader.setVector2("lightPositions[3]", lightPositions[3]);
    gFXShader.setVector2("lightPositions[4]", lightPositions[4]);
    gFXShader.setVector2("lightPositions[5]", lightPositions[5]);
    gFXShader.setVector2("lightPositions[6]", lightPositions[6]);
    gFXShader.setVector2("lightPositions[7]", lightPositions[7]);

    gCurrentScene->render();
    //between levels
    if (loadingSceneID >= 0) drawLoadingPopup(loadingSceneID);
    EndDrawing();
}

void transitionToScene(int nextSceneID)
{
    if (nextSceneID < 0 || nextSceneID >= (int)gLevels.size()) return;

    // show last frame as the loading popup before switching
    if (shouldShowLoadingPopup(nextSceneID))
    {
        renderFrame(nextSceneID);
    }

    switchToScene(gLevels[nextSceneID]);
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Bug Breach");
    InitAudioDevice();

    // load shared stuff
    gFXShader.load("shaders/vertex.glsl", "shaders/fragment.glsl");
    gHealthBarTexture = LoadTexture("assets/game/ui_healthbar_sheet.png");
    gLoadingPopupTexture = LoadTexture("assets/game/loading.png");
    gVictoryPopupTexture = LoadTexture("assets/game/victory.png");
    gWinSound  = LoadSound("assets/game/sfx_win.wav");
    gLoseSound = LoadSound("assets/game/sfx_lose.wav");
    if (gWinSound.frameCount > 0)  SetSoundVolume(gWinSound, 0.65f);
    if (gLoseSound.frameCount > 0) SetSoundVolume(gLoseSound, 0.65f);

    // create every scene
    gMenu      = new Menu     (ORIGIN, "#1a1a2e");
    gLevelA    = new LevelA   (ORIGIN, "#0d1117");
    gLevelB    = new LevelB   (ORIGIN, "#0a1628");
    gLevelC    = new LevelC   (ORIGIN, "#0d0d1a");
    gLoseScene = new LoseScene(ORIGIN, "#1a0000");
    gWinScene  = new WinScene (ORIGIN, "#001a00");

    // order scenes
    gLevels.push_back(gMenu);
    gLevels.push_back(gLevelA);
    gLevels.push_back(gLevelB);
    gLevels.push_back(gLevelC);
    gLevels.push_back(gLoseScene);
    gLevels.push_back(gWinScene);

    // open on menu
    switchToScene(gLevels[SCENE_MENU]);

    SetTargetFPS(FPS);
}

void processInput()
{
    if (WindowShouldClose())
    {
        gAppStatus = TERMINATED;
        return;
    }

    bool leftMouseClicked  = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool rightMouseClicked = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

    // debug scene hotkeys, probably gonna keep for presentation just in case I lose
    int debugSceneID = -1;
    if (IsKeyPressed(KEY_SEVEN))
        debugSceneID = SCENE_MENU;
    if (IsKeyPressed(KEY_EIGHT))
        debugSceneID = SCENE_LEVELA;
    if (IsKeyPressed(KEY_NINE))
        debugSceneID = SCENE_LEVELB;
    if (IsKeyPressed(KEY_ZERO))
        debugSceneID = SCENE_LEVELC;
    if (IsKeyPressed(KEY_MINUS))
        debugSceneID = SCENE_LOSE;
    if (IsKeyPressed(KEY_EQUAL))
        debugSceneID = SCENE_WIN;

    if (debugSceneID != -1)
    {
        transitionToScene(debugSceneID);
        return;
    }

    // only level scenes use tower controls
    if (gCurrentLevelIndex >= SCENE_LEVELA && gCurrentLevelIndex <= SCENE_LEVELC)
    {
        //swap the selected tower
        bool towerKeyPressed = false;
        if (IsKeyPressed(KEY_ONE))   { gSelectedTower = FIREWALL_T;   towerKeyPressed = true; }
        if (IsKeyPressed(KEY_TWO))   { gSelectedTower = ENCRYPTION_T; towerKeyPressed = true; }
        if (IsKeyPressed(KEY_THREE)) { gSelectedTower = SCANNER_T;    towerKeyPressed = true; }
        if (towerKeyPressed)
        {
            GameState *state = gCurrentScene->getStatePtr();
            if (state->towerSelectSound.frameCount > 0)
            {
                PlaySound(state->towerSelectSound);
            }
        }
    }

    // left click places towers but can also start the duel
    if (leftMouseClicked &&
        gCurrentLevelIndex >= SCENE_LEVELA && gCurrentLevelIndex <= SCENE_LEVELC)
    {
        GameState *state = gCurrentScene->getStatePtr();

        if (state->map != nullptr && !state->modalActive)
        {
            Vector2 mouse = GetMousePosition();
            int col, row;
            bool clickedHacker = false;
            if (state->hacker != nullptr && state->hacker->isActive())
            {
                Vector2 hackerPosition = state->hacker->getPosition();
                Vector2 hackerSize     = state->hacker->getColliderDimensions();
                clickedHacker = fabsf(mouse.x - hackerPosition.x) < hackerSize.x / 2.0f &&
                                fabsf(mouse.y - hackerPosition.y) < hackerSize.y / 2.0f;
            }
            bool placementAttempted = !clickedHacker;
            bool placementSucceeded = false;

            // only open placement tiles can hold towers
            if (!clickedHacker &&
                state->map->worldToTile(mouse, &col, &row) &&
                state->map->isPlaceable(col, row))
            {
                Vector2 center = state->map->tileCenter(col, row);
                bool occupied  = false;

                // one tower per tile
                for (int i = 0; i < state->towerCount; i++)
                {
                    if (!state->towers[i].isActive()) continue;

                    Vector2 towerPosition = state->towers[i].getPosition();
                    if (fabsf(towerPosition.x - center.x) < 2.0f &&
                        fabsf(towerPosition.y - center.y) < 2.0f)
                    {
                        occupied = true;
                        break;
                    }
                }

                // tower cost depends on which one is selected
                int cost = TOWER_COST_SCANNER;
                if (gSelectedTower == FIREWALL_T)
                {
                    cost = TOWER_COST_FIREWALL;
                }
                else if (gSelectedTower == ENCRYPTION_T)
                {
                    cost = TOWER_COST_ENCRYPTION;
                }

                // only place if the tile is free and the player can afford it
                if (!occupied && state->currency >= cost)
                {
                    // tower pool is reused, so grab the first inactive slot
                    for (int i = 0; i < state->towerCount; i++)
                    {
                        if (state->towers[i].isActive()) continue;

                        // shared setup every tower gets
                        state->towers[i].setPosition(center);
                        state->towers[i].setColliderDimensions({ 40.0f, 40.0f });
                        state->towers[i].setAIType(TOWER_AI);
                        state->towers[i].setEntityType(NPC);
                        state->towers[i].setAcceleration({ 0.0f, 0.0f });
                        state->towers[i].setTowerKind(gSelectedTower);

                        // each tower type gets its own sprite, range, and fire rate
                        if (gSelectedTower == FIREWALL_T)
                        {
                            state->towers[i].setTexture("assets/game/tower_firewall.png");
                            state->towers[i].setTextureType(ATLAS);
                            state->towers[i].setSpriteSheetDimensions({ 3.0f, 3.0f });

                            std::map<Direction, std::vector<int>> firewallAtlas = {
                                { UP_LEFT,    { 0 } },
                                { UP,         { 1 } },
                                { UP_RIGHT,   { 2 } },
                                { LEFT,       { 3 } },
                                { IDLE_DIR,   { 4 } },
                                { RIGHT,      { 5 } },
                                { DOWN_LEFT,  { 6 } },
                                { DOWN,       { 7 } },
                                { DOWN_RIGHT, { 8 } },
                            };

                            state->towers[i].setAnimationAtlas(firewallAtlas);
                            state->towers[i].setDirection(IDLE_DIR);
                            state->towers[i].setScale({ 50.0f, 50.0f });
                            state->towers[i].setColliderDimensions({ 50.0f, 50.0f });
                            state->towers[i].setRange(95.0f);
                            state->towers[i].setFireCooldown(0.30f);
                        }
                        else if (gSelectedTower == ENCRYPTION_T)
                        {
                            state->towers[i].setTexture("assets/game/tower_encryption.png");
                            state->towers[i].setTextureType(ATLAS);
                            state->towers[i].setSpriteSheetDimensions({ 3.0f, 3.0f });

                            std::map<Direction, std::vector<int>> encryptionAtlas = {
                                { UP_LEFT,    { 0 } },
                                { UP,         { 1 } },
                                { UP_RIGHT,   { 2 } },
                                { LEFT,       { 3 } },
                                { IDLE_DIR,   { 4 } },
                                { RIGHT,      { 5 } },
                                { DOWN_LEFT,  { 6 } },
                                { DOWN,       { 7 } },
                                { DOWN_RIGHT, { 8 } },
                            };

                            state->towers[i].setAnimationAtlas(encryptionAtlas);
                            state->towers[i].setDirection(IDLE_DIR);
                            state->towers[i].setScale({ 50.0f, 50.0f });
                            state->towers[i].setColliderDimensions({ 50.0f, 50.0f });
                            state->towers[i].setRange(125.0f);
                            state->towers[i].setFireCooldown(0.75f);
                        }
                        else
                        {
                            // scanner only needs a single sprite
                            state->towers[i].setTexture("assets/game/tower_scanner.png");
                            state->towers[i].setScale({ 40.0f, 40.0f });
                            state->towers[i].setRange(165.0f);
                            state->towers[i].setFireCooldown(0.30f);
                        }

                        // arm the tower and charge the player right away
                        state->towers[i].resetFireTimer();
                        state->towers[i].activate();
                        state->currency -= cost;
                        placementSucceeded = true;

                        // reuse the old place-tower sound slot
                        if (state->jumpSound.frameCount > 0)
                        {
                            PlaySound(state->jumpSound);
                        }

                        break;
                    }
                }
            }

            // clicking the hacker starts the duel and stops it from running
            if (clickedHacker)
            {
                state->duelActive = true;
                state->modalActive = true;
                state->hacker->deactivate();

                if (state->hackerSound.frameCount > 0)
                {
                    PlaySound(state->hackerSound);
                }
            }
            else if (placementAttempted && !placementSucceeded &&
                     state->invalidSound.frameCount > 0)
            {
                PlaySound(state->invalidSound);
            }
        }
    }

    // right click fires an sd card from the pc cannon
    if (rightMouseClicked &&
        gCurrentLevelIndex >= SCENE_LEVELA && gCurrentLevelIndex <= SCENE_LEVELC)
    {
        GameState *state = gCurrentScene->getStatePtr();

        if (!state->modalActive)
        {
            Vector2 mousePosition = GetMousePosition();
            Vector2 cannon        = state->pcCannonPos;
            float dx = mousePosition.x - cannon.x;
            float dy = mousePosition.y - cannon.y;
            float magnitude = sqrtf(dx * dx + dy * dy);

            // skip bad zero-length shots
            if (magnitude > 0.001f)
            {
                Vector2 direction = { dx / magnitude, dy / magnitude };

                // grab the first inactive sd card from the pool
                for (int i = 0; i < state->sdCardCount; i++)
                {
                    if (state->sdCards[i].isActive()) continue;

                    // give the shot its movement and visuals
                    state->sdCards[i].setTexture("assets/game/sd_card.png");
                    state->sdCards[i].setPosition(cannon);
                    state->sdCards[i].setMovement(direction);
                    state->sdCards[i].setSpeed(500);
                    state->sdCards[i].setAcceleration({ 0.0f, 0.0f });
                    state->sdCards[i].setScale({ 80.0f, 60.0f });
                    state->sdCards[i].setColliderDimensions({ 24.0f, 10.0f });
                    state->sdCards[i].setColor(WHITE);
                    state->sdCards[i].setAngle(atan2f(direction.y, direction.x) * (180.0f / PI));
                    state->sdCards[i].setProjectileDamage(1);
                    state->sdCards[i].setTowerKind(NO_TOWER_T);
                    state->sdCards[i].activate();
                    // tiny flash on the pc cannon
                    gPcFlashTimer = PC_FLASH_DURATION;

                    if (state->sdShootSound.frameCount > 0)
                    {
                        PlaySound(state->sdShootSound);
                    }
                    else if (state->shootSound.frameCount > 0)
                    {
                        PlaySound(state->shootSound);
                    }

                    break;
                }
            }
        }
    }

    gCurrentScene->processInput();
}

void update()
{
    float ticks     = (float)GetTime();
    float frameTime = ticks - gPreviousTicks;
    float deltaTime = frameTime;
    gPreviousTicks  = ticks;

    deltaTime += gTimeAccumulator;

    if (gPcFlashTimer > 0.0f)
    {
        gPcFlashTimer = fmaxf(0.0f, gPcFlashTimer - frameTime);
    }

    if (deltaTime < FIXED_TIMESTEP)
    {
        gTimeAccumulator = deltaTime;
        return;
    }

    while (deltaTime >= FIXED_TIMESTEP)
    {
        gCurrentScene->update(FIXED_TIMESTEP);
        deltaTime -= FIXED_TIMESTEP;
    }

    gTimeAccumulator = deltaTime;
}

void render()
{
    renderFrame();
}

void shutdown()
{
    delete gMenu;
    delete gLevelA;
    delete gLevelB;
    delete gLevelC;
    delete gLoseScene;
    delete gWinScene;

    gMenu      = nullptr;
    gLevelA    = nullptr;
    gLevelB    = nullptr;
    gLevelC    = nullptr;
    gLoseScene = nullptr;
    gWinScene  = nullptr;

    for (int i = 0; i < NUMBER_OF_LEVELS; i++)
    {
        gLevels[i] = nullptr;
    }
    gLevels.clear();

    gFXShader.unload();
    if (gHealthBarTexture.id != 0) UnloadTexture(gHealthBarTexture);
    if (gLoadingPopupTexture.id != 0) UnloadTexture(gLoadingPopupTexture);
    if (gVictoryPopupTexture.id != 0) UnloadTexture(gVictoryPopupTexture);

    UnloadSound(gWinSound);
    UnloadSound(gLoseSound);

    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();

        if (gCurrentScene->getState().nextSceneID >= 0)
        {
            int nextSceneID = gCurrentScene->getState().nextSceneID;

            if (nextSceneID == SCENE_WIN && gWinSound.frameCount > 0)
            {
                PlaySound(gWinSound);
            }
            else if (nextSceneID == SCENE_LOSE && gLoseSound.frameCount > 0)
            {
                PlaySound(gLoseSound);
            }
            transitionToScene(nextSceneID);
        }

        render();
    }

    shutdown();

    return 0;
}
