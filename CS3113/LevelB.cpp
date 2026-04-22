#include "LevelB.h"
#include "globallevelhelpers.h"

LevelB::LevelB()                                      : Scene { {0.0f}, "#000000" } {}
LevelB::LevelB(Vector2 origin, const char *bgHexCode) : Scene { origin, bgHexCode } {}

LevelB::~LevelB() { shutdown(); }

void LevelB::initialise()
{
    // same logic as LevelA
    shutdown();
    resetSharedLevelState(mGameState,
                          mAwaitingWaveStart,
                          mShowSafePopup,
                          mPendingSceneID,
                          mWaveSizes[0],
                          DUEL_TIME);
    mHackerReachedMidpoint    = false;
    mHackerMidpoint           = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f };
    mWaveState                = BETWEEN_WAVES;
    mWaveStateTimer           = 2.0f;
    int scramble[DUEL_LINES]  = { 2, 4, 0, 3, 1 };
    resetDuelState(scramble, DUEL_LINES, mCodeOrder, mDuelCursor, mDuelSelected, mDuelWon);

    // same logic as LevelA
    mGameState.map = new Map(COLS, ROWS, mLevelData, "assets/game/bug_breach_tileset.png",
                             TILE_SIZE, 9, 1, mOrigin);
    mGameState.map->setPlaceableTiles({1});

    Map *m = mGameState.map;
    // lay out the u-turn path
    mPathWaypoints.clear();
    mPathWaypoints.push_back({ m->getLeftBoundary() - 30.0f, m->tileCenter(0, 2).y });
    mPathWaypoints.push_back(m->tileCenter(16, 2));
    mPathWaypoints.push_back(m->tileCenter(16, 9));
    mPathWaypoints.push_back(m->tileCenter(2, 9));

    mPCPosition = m->tileCenter(2, 9);
    // pc sits on the left side in this level
    initialisePCCore(mGameState,
                     mPCPosition,
                     { mPCPosition.x + 76.0f, mPCPosition.y },
                     "assets/game/pc_core_right.png");

    // same logic as LevelA
    initialiseEnemyPool(mGameState, SCENE_LEVELB);
    initialiseTowerPool(mGameState);
    initialiseOrbPool(mGameState);
    initialiseSDCardPool(mGameState);
    initialiseHackerPool(mGameState);
    loadLevelAudio(mGameState, "assets/game/bgm_level_b.wav");
}

void LevelB::processInput()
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
                        SCENE_LEVELC);
        return;
    }

    // same logic as LevelA
    handleProgressionInput(mGameState,
                           mAwaitingWaveStart,
                           mShowSafePopup,
                           mPendingSceneID,
                           mWaveState);
}

void LevelB::update(float dt)
{
    // same logic as LevelA
    if (updateCommonLevelState(mGameState, dt)) return;

    // harder level 2
    const SpawnTuning spawnTuning = { 90, 160, 290.0f, 55, 8, 90, 4, 55 };
    const VirusMotionTuning virusMotion = { 262.0f, 140.0f, 54.0f, 4.8f };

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
                    14,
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

void LevelB::render()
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

void LevelB::shutdown()
{
    // same logic as LevelA
    shutdownSharedState(mGameState);
    mAwaitingWaveStart = false;
    mShowSafePopup = false;
    mPendingSceneID = -1;
}
