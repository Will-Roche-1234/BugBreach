#include "LevelA.h"
#include "globallevelhelpers.h"

LevelA::LevelA()                                      : Scene { {0.0f}, "#000000" } {}
LevelA::LevelA(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

LevelA::~LevelA() { shutdown(); }

void LevelA::initialise()
{
    shutdown();
    //reset the level state
    resetSharedLevelState(mGameState,
                          mAwaitingWaveStart,
                          mShowSafePopup,
                          mPendingSceneID,
                          mWaveSizes[0],
                          DUEL_TIME);
    mWaveState                = BETWEEN_WAVES;
    mWaveStateTimer           = 2.0f;
    int scramble[DUEL_LINES]  = { 3, 0, 4, 1, 2 };
    resetDuelState(scramble, DUEL_LINES, mCodeOrder, mDuelCursor, mDuelSelected, mDuelWon);

    // build the map and mark the open tower tiles
    mGameState.map = new Map(COLS, ROWS,
                             mLevelData,
                             "assets/game/bug_breach_tileset.png",
                             TILE_SIZE, 9, 1,
                             mOrigin);
    mGameState.map->setPlaceableTiles({1});

    Map *m = mGameState.map;
    // lay out the path enemies will follow
    mPathWaypoints.clear();
    mPathWaypoints.push_back({ m->getLeftBoundary() - 30.0f, m->tileCenter(0, 2).y });
    mPathWaypoints.push_back(m->tileCenter(9, 2));
    mPathWaypoints.push_back(m->tileCenter(9, 9));
    mPathWaypoints.push_back(m->tileCenter(19, 9));

    mPCPosition = m->tileCenter(19, 9);
    //pc & cannon together
    initialisePCCore(mGameState,
                     { mPCPosition.x - 25.0f, mPCPosition.y },
                     { mPCPosition.x - 76.0f, mPCPosition.y },
                     "assets/game/pc_core_left.png");

    // preload every reusable pool the level needs
    initialiseEnemyPool(mGameState, SCENE_LEVELA);
    initialiseTowerPool(mGameState);
    initialiseOrbPool(mGameState);
    initialiseSDCardPool(mGameState);
    initialiseHackerPool(mGameState);
    loadLevelAudio(mGameState, "assets/game/bgm_level_a.wav");
}

void LevelA::processInput()
{
    // once the duel is started, only duel controls should run
    if (mGameState.duelActive)
    {
        handleDuelInput(mGameState,
                        mShowSafePopup,
                        mPendingSceneID,
                        mCodeOrder,
                        DUEL_LINES,
                        mDuelCursor,
                        mDuelSelected,
                        mDuelWon,
                        SCENE_LEVELB);
        return;
    }

    //otherwise regular controls
    handleProgressionInput(mGameState,
                           mAwaitingWaveStart,
                           mShowSafePopup,
                           mPendingSceneID,
                           mWaveState);
}

void LevelA::update(float dt)
{
    // early out if the level already ended or the duel is active
    if (updateCommonLevelState(mGameState, dt)) return;

    // easy level 1
    const SpawnTuning spawnTuning = { 80, 150, 286.0f, 50, 8, 80, 4, 50 };
    const VirusMotionTuning virusMotion = { 262.0f, 140.0f, 54.0f, 4.8f };

    // shared helpers run the whole wave loop
    updateWaveState(mGameState,
                    mAwaitingWaveStart,
                    dt,
                    mPathWaypoints,
                    mWaveState,
                    mWaveStateTimer,
                    TOTAL_WAVES,
                    BETWEEN_DELAY,
                    mWaveSizes,
                    mSpawnIntervals,
                    &mWaveEnemyTypes[0][0],
                    12,
                    spawnTuning,
                    (int)HACKER_SPEED);
    // move all active enemies
    updateActiveEnemies(mGameState, dt);
    // viruses get a special loss check
    if (updateVirusEnemies(mGameState, dt, virusMotion)) return;
    // towers choose targets and request shots
    updateTowers(mGameState, dt);
    // move both projectile pools
    updateProjectilePool(mGameState.orbs, mGameState.orbCount, dt);
    updateProjectilePool(mGameState.sdCards, mGameState.sdCardCount, dt);
    //then handle collides
    checkProjectileHits(mGameState,
                        mGameState.orbs,
                        mGameState.orbCount,
                        spawnTuning.malwareChildSpeed,
                        mPathWaypoints);
    checkProjectileHits(mGameState,
                        mGameState.sdCards,
                        mGameState.sdCardCount,
                        spawnTuning.malwareChildSpeed,
                        mPathWaypoints);
    // final check for anything reaching the pc
    if (checkEnemiesReachedPC(mGameState)) return;
}

void LevelA::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));
    // only  map is shader-rendered so flashes color the board underneath
    //and towers, enemies, projectiles, and UI stay on top
    gFXShader.begin();
    mGameState.map->render();
    gFXShader.end();

    renderTowers(mGameState);
    if (mGameState.pcCore != nullptr) mGameState.pcCore->render();
    renderEnemyPool(mGameState);
    renderProjectilePool(mGameState.orbs, mGameState.orbCount);
    renderProjectilePool(mGameState.sdCards, mGameState.sdCardCount);
    renderHacker(mGameState);

    // hud config tweaks which shared labels show up in this level
    const HUDRenderConfig hudConfig = { true, false, true, nullptr, 0, 0 };
    renderHUD(mGameState, TOTAL_WAVES, mWaveState, mWaveStateTimer, mAwaitingWaveStart, hudConfig);
    if (mWaveState == HACKER_PHASE)
        renderCenteredText("! HACKER INCOMING !", SCREEN_HEIGHT / 2 - 48, 96, RED);
    renderSafePopup(mShowSafePopup);
    renderDuelOverlay(mGameState,
                      mCodeSolution,
                      mCodeOrder,
                      DUEL_LINES,
                      mDuelCursor,
                      mDuelSelected,
                      DUEL_TIME);
}

void LevelA::shutdown()
{
    // shared helper frees every pooled object for the level
    shutdownSharedState(mGameState);
    mAwaitingWaveStart = false;
    mShowSafePopup = false;
    mPendingSceneID = -1;
}
