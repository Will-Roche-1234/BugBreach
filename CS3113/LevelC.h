#include "Scene.h"
#include "ShaderProgram.h"

#ifndef LEVEL_C_H
#define LEVEL_C_H

// Declared in main.cpp
extern ShaderProgram gFXShader;
extern TowerType     gSelectedTower;
extern Texture2D     gHealthBarTexture;

// level c is the hardest map with a long zig-zag path

class LevelC : public Scene
{
private:
    static constexpr int   COLS      = 20;
    static constexpr int   ROWS      = 12;
    static constexpr float TILE_SIZE = 50.0f;

    // this path runs right, back left, then right again into the pc
    unsigned int mLevelData[COLS * ROWS] = {
        1,8,1,1,1,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,8,1,1,1,1,1,1,1,1,1,8,1,1,1,1,1,
        2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,5,1,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,8,3,1,
        1,1,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,1,
        1,1,6,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1,
        1,1,3,1,1,1,1,1,1,1,9,1,1,1,1,1,1,1,1,8,
        1,1,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        1,1,3,1,1,8,1,1,1,1,1,1,1,8,1,1,1,1,1,1,
        1,1,4,2,2,2,2,2,2,2,2,2,2,2,2,2,2,9,1,1,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,8,1,1,1,
        1,1,1,8,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,1,
    };

    // same members as LevelA
    std::vector<Vector2> mPathWaypoints;
    Vector2 mPCPosition = {};

    static constexpr int   TOTAL_WAVES    = 3;
    static constexpr float BETWEEN_DELAY  = 2.0f;

    int   mWaveSizes[TOTAL_WAVES]        = { 10, 14, 16 };
    float mSpawnIntervals[TOTAL_WAVES]   = { 1.4f, 1.0f, 0.7f };

    //enemy type per slot per wave
    EnemyKind mWaveEnemyTypes[TOTAL_WAVES][16] = {
        { KIND_BUG,     KIND_VIRUS, KIND_WORM,    KIND_MALWARE, KIND_BUG,     KIND_WORM,    KIND_VIRUS, KIND_MALWARE,
          KIND_BUG,     KIND_WORM,  NO_ENEMY,     NO_ENEMY,     NO_ENEMY,     NO_ENEMY,     NO_ENEMY,   NO_ENEMY },
        { KIND_MALWARE, KIND_VIRUS, KIND_WORM,    KIND_BUG,     KIND_MALWARE, KIND_WORM,    KIND_VIRUS, KIND_BUG,
          KIND_MALWARE, KIND_WORM,  KIND_VIRUS,   KIND_BUG,     KIND_WORM,    KIND_MALWARE, NO_ENEMY,   NO_ENEMY },
        { KIND_VIRUS,   KIND_MALWARE, KIND_WORM,  KIND_BUG,     KIND_VIRUS,   KIND_WORM,    KIND_MALWARE, KIND_BUG,
          KIND_VIRUS,   KIND_WORM,    KIND_MALWARE, KIND_BUG,   KIND_WORM,    KIND_VIRUS,   KIND_MALWARE, KIND_BUG }
    };

    int       mWaveState      = 0;
    float     mWaveStateTimer = 0.0f;
    bool      mAwaitingWaveStart = false;
    bool      mShowSafePopup     = false;
    int       mPendingSceneID    = -1;

    static constexpr float DUEL_TIME    = 60.0f;
    static constexpr float HACKER_SPEED = 134.0f;

    static constexpr int DUEL_LINES = 6;
    const char *mCodeSolution[DUEL_LINES] = {
        "def twoSum(nums, target):",
        "    seen = {}",
        "    for i, n in enumerate(nums):",
        "        diff = target - n",
        "        if diff in seen: return [seen[diff], i]",
        "        seen[n] = i"
    };
    int  mCodeOrder[DUEL_LINES]  = { 3, 5, 0, 2, 4, 1 }; // same scrambled-order pattern as LevelA
    int  mDuelCursor   = 0;
    int  mDuelSelected = -1;
    bool mDuelWon      = false;

public:
    LevelC();
    LevelC(Vector2 origin, const char *bgHexCode);
    ~LevelC();

    void initialise() override;
    void processInput() override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif
