#include "LevelC.h"
#include "globallevelhelpers.h"

LevelC::LevelC()                                      : Scene { {0.0f}, "#000000" } {}
LevelC::LevelC(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

LevelC::~LevelC() { shutdown(); }

void LevelC::initialise()
{
    // same logic as LevelA
    shutdown();
    resetSharedLevelState(mGameState,
                          mAwaitingWaveStart,
                          mShowSafePopup,
                          mPendingSceneID,
                          mWaveSizes[0],
                          DUEL_TIME);
    mWaveState                = BETWEEN_WAVES;
    mWaveStateTimer           = 2.0f;
    int scramble[DUEL_LINES]  = { 3, 5, 0, 2, 4, 1 };
    resetDuelState(scramble, DUEL_LINES, mCodeOrder, mDuelCursor, mDuelSelected, mDuelWon);

    // same logic as LevelA
    mGameState.map = new Map(COLS, ROWS, mLevelData, "assets/game/bug_breach_tileset.png",
                             TILE_SIZE, 9, 1, mOrigin);
    mGameState.map->setPlaceableTiles({1});

    Map *m = mGameState.map;
    // lay out the zig-zag path
    mPathWaypoints.clear();
    mPathWaypoints.push_back({ m->getLeftBoundary() - 30.0f, m->tileCenter(0, 2).y });
    mPathWaypoints.push_back(m->tileCenter(18, 2));
    mPathWaypoints.push_back(m->tileCenter(18, 5));
    mPathWaypoints.push_back(m->tileCenter(2, 5));
    mPathWaypoints.push_back(m->tileCenter(2, 9));
    mPathWaypoints.push_back(m->tileCenter(17, 9));

    mPCPosition = m->tileCenter(17, 9);
    // pc sits on the right side again for the final level
    initialisePCCore(mGameState,
                     mPCPosition,
                     { mPCPosition.x - 76.0f, mPCPosition.y },
                     "assets/game/pc_core_left.png");

    // same logic as LevelA
    initialiseEnemyPool(mGameState, SCENE_LEVELC);
    initialiseTowerPool(mGameState);
    initialiseOrbPool(mGameState);
    initialiseSDCardPool(mGameState);
    initialiseHackerPool(mGameState);
    loadLevelAudio(mGameState, "assets/game/bgm_level_c.wav");
}

void LevelC::processInput()
{
    // same logic as LevelA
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
                        SCENE_WIN);
        return;
    }

    // same logic as LevelA
    handleProgressionInput(mGameState,
                           mAwaitingWaveStart,
                           mShowSafePopup,
                           mPendingSceneID,
                           mWaveState);
}

void LevelC::update(float dt)
{
    // same logic as LevelA
    if (updateCommonLevelState(mGameState, dt)) return;

    // super hard level 3
    const SpawnTuning spawnTuning = { 100, 170, 294.0f, 65, 10, 100, 4, 65 };
    const VirusMotionTuning virusMotion = { 264.0f, 148.0f, 60.0f, 5.0f };

    // same logic as LevelA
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
                    16,
                    spawnTuning,
                    (int)HACKER_SPEED);
    updateActiveEnemies(mGameState, dt);
    if (updateVirusEnemies(mGameState, dt, virusMotion)) return;
    updateTowers(mGameState, dt);
    updateProjectilePool(mGameState.orbs, mGameState.orbCount, dt);
    updateProjectilePool(mGameState.sdCards, mGameState.sdCardCount, dt);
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
    if (checkEnemiesReachedPC(mGameState)) return;
}

void LevelC::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));
    // same logic as LevelA
    gFXShader.begin();
    mGameState.map->render();
    gFXShader.end();

    renderTowers(mGameState);
    if (mGameState.pcCore != nullptr) mGameState.pcCore->render();
    renderEnemyPool(mGameState);
    renderProjectilePool(mGameState.orbs, mGameState.orbCount);
    renderProjectilePool(mGameState.sdCards, mGameState.sdCardCount);
    renderHacker(mGameState);

    // same logic as LevelA
    const HUDRenderConfig hudConfig = { true, true, true, "CLICK TO INTERCEPT", 18, SCREEN_HEIGHT - 30 };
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

void LevelC::shutdown()
{
    // same logic as LevelA
    shutdownSharedState(mGameState);
    mAwaitingWaveStart = false;
    mShowSafePopup = false;
    mPendingSceneID = -1;
}
