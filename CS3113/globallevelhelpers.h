#ifndef GLOBALLEVELHELPERS_H
#define GLOBALLEVELHELPERS_H

#include "Scene.h"
#include "ShaderProgram.h"

extern ShaderProgram gFXShader;
extern TowerType     gSelectedTower;
extern Texture2D     gHealthBarTexture;
extern Texture2D     gVictoryPopupTexture;
extern Texture2D     gLoadingPopupTexture;

// shared wave states for all three levels
enum WaveState { BETWEEN_WAVES, SPAWNING, WAITING_CLEAR, HACKER_PHASE, DUEL_STATE };

struct SpawnTuning
{
    int   bugSpeed;
    int   virusSpeed;
    float virusSpawnRadius;
    int   malwareSpeed;
    int   malwareHP;
    int   wormSpeed;
    int   wormHP;
    int   malwareChildSpeed;
};

struct VirusMotionTuning
{
    float outerRadiusThreshold;
    float outerCollapseSpeed;
    float innerCollapseSpeed;
    float angularVelocity;
};

struct HUDRenderConfig
{
    bool        showBetweenWaveCountdown;
    bool        showBossWaveLabel;
    bool        showEncryptionTowerLabel;
    const char *hackerPhasePromptText;
    int         hackerPhasePromptFontSize;
    int         hackerPhasePromptY;
};

// reset the shared parts of gamestate
void resetSharedLevelState(GameState &gameState,
                           bool &awaitingWaveStart,
                           bool &showSafePopup,
                           int &pendingSceneID,
                           int initialWaveSize,
                           float duelTime);
// put the duel back into its starting order
void resetDuelState(const int *scramble,
                    int lineCount,
                    int codeOrder[],
                    int &duelCursor,
                    int &duelSelected,
                    bool &duelWon);
//setup helpers for each reusable pool
void initialiseEnemyPool(GameState &gameState, int levelSceneID);
void initialiseTowerPool(GameState &gameState);
void initialiseOrbPool(GameState &gameState);
void initialiseSDCardPool(GameState &gameState);
void initialiseHackerPool(GameState &gameState);
void initialisePCCore(GameState &gameState,
                      const Vector2 &corePos,
                      const Vector2 &cannonPos,
                      const char *texturePath);
void loadLevelAudio(GameState &gameState, const char *musicPath);
//shared update path
bool updateCommonLevelState(GameState &gameState, float dt);
void updateWaveState(GameState &gameState,
                     bool &awaitingWaveStart,
                     float dt,
                     const std::vector<Vector2> &waypoints,
                     int &waveState,
                     float &waveStateTimer,
                     int totalWaves,
                     float betweenDelay,
                     const int *waveSizes,
                     const float *spawnIntervals,
                     const EnemyKind *waveEnemyTypes,
                     int waveStride,
                     const SpawnTuning &spawnTuning,
                     int hackerSpeed);
void updateActiveEnemies(GameState &gameState, float dt);
bool updateVirusEnemies(GameState &gameState, float dt, const VirusMotionTuning &tuning);
void updateTowers(GameState &gameState, float dt);
void updateProjectilePool(Entity *projectiles, int projectileCount, float dt);
// shared hit and progression checks
void checkProjectileHits(GameState &gameState,
                         Entity *projectiles,
                         int projectileCount,
                         int malwareChildSpeed,
                         const std::vector<Vector2> &waypoints);
bool checkEnemiesReachedPC(GameState &gameState);
// shared input for popups and the duel
void handleDuelInput(GameState &gameState,
                     bool &showSafePopup,
                     int &pendingSceneID,
                     int codeOrder[],
                     int lineCount,
                     int &duelCursor,
                     int &duelSelected,
                     bool &duelWon,
                     int nextSceneID);
void handleProgressionInput(GameState &gameState,
                            bool &awaitingWaveStart,
                            bool &showSafePopup,
                            int &pendingSceneID,
                            int waveState);
// shared drawing helpers
void renderCenteredText(const char *text, int y, int fontSize, Color colour);
void renderTowers(GameState &gameState);
void renderEnemyPool(GameState &gameState);
void renderProjectilePool(Entity *projectiles, int projectileCount);
void renderHacker(GameState &gameState);
void renderHUD(const GameState &gameState,
               int totalWaves,
               int waveState,
               float waveStateTimer,
               bool awaitingWaveStart,
               const HUDRenderConfig &config);
void renderSafePopup(bool showSafePopup);
void renderDuelOverlay(const GameState &gameState,
                       const char *const codeSolution[],
                       int codeOrder[],
                       int lineCount,
                       int duelCursor,
                       int duelSelected,
                       float duelTime);
// free everything the helpers allocate at once
void shutdownSharedState(GameState &gameState);

#endif
