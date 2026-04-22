#include "Scene.h"
#include "ShaderProgram.h"

#ifndef LEVEL_B_H
#define LEVEL_B_H

// Declared in main.cpp
extern ShaderProgram gFXShader;
extern TowerType     gSelectedTower;
extern Texture2D     gHealthBarTexture;

// level b adds malware and flips into a u-turn path

class LevelB : public Scene
{
private:
    static constexpr int   COLS      = 20;
    static constexpr int   ROWS      = 12;
    static constexpr float TILE_SIZE = 50.0f;

    // row 2 goes right, row 9 comes back left into the pc
    unsigned int mLevelData[COLS * ROWS] = {
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        1,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,8,1,1,1,
        2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,5,1,1,1,
        1,1,1,8,1,1,1,1,1,1,1,1,1,1,1,1,3,1,1,1,
        1,1,1,1,1,1,1,1,1,1,1,8,1,1,1,1,3,1,1,1,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,1,1,1,
        1,1,8,1,1,1,1,1,1,1,9,1,1,1,8,1,3,1,1,1,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,1,1,1,
        1,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,3,1,1,1,
        1,1,9,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1,1,1,
        1,1,1,1,1,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,
        1,1,1,8,1,1,1,1,1,1,1,1,1,1,8,1,1,1,1,1,
    };

    // same members as LevelA, but path, pc target, hacker midpoint unique to this layout
    std::vector<Vector2> mPathWaypoints;
    Vector2 mPCPosition = {};
    Vector2 mHackerMidpoint = {};
    bool    mHackerReachedMidpoint = false;

    static constexpr int   TOTAL_WAVES    = 3;
    static constexpr float BETWEEN_DELAY  = 2.5f;

    int   mWaveSizes[TOTAL_WAVES]        = { 9, 12, 14 };
    float mSpawnIntervals[TOTAL_WAVES]   = { 1.8f, 1.3f, 0.9f };

    //enemy type per slot per wave
    EnemyKind mWaveEnemyTypes[TOTAL_WAVES][14] = {
        { KIND_VIRUS, KIND_BUG,     KIND_WORM,  KIND_VIRUS, KIND_BUG,     KIND_WORM,
          KIND_VIRUS, KIND_BUG,     KIND_WORM,  NO_ENEMY,   NO_ENEMY,     NO_ENEMY,
          NO_ENEMY,   NO_ENEMY },
        { KIND_BUG,   KIND_VIRUS,   KIND_WORM,  KIND_MALWARE, KIND_VIRUS, KIND_BUG,
          KIND_WORM,  KIND_MALWARE, KIND_VIRUS, KIND_BUG,     KIND_WORM,  KIND_MALWARE,
          NO_ENEMY,   NO_ENEMY },
        { KIND_VIRUS, KIND_MALWARE, KIND_WORM,  KIND_BUG,     KIND_VIRUS, KIND_WORM,
          KIND_MALWARE, KIND_BUG,   KIND_WORM,  KIND_VIRUS,   KIND_MALWARE, KIND_BUG,
          KIND_WORM,  KIND_VIRUS }
    };

    int       mWaveState      = 0;
    float     mWaveStateTimer = 0.0f;
    bool      mAwaitingWaveStart = false;
    bool      mShowSafePopup     = false;
    int       mPendingSceneID    = -1;

    // duel is quicker here and the hacker moves faster
    static constexpr float DUEL_TIME    = 45.0f;
    static constexpr float HACKER_SPEED = 134.0f;

    static constexpr int DUEL_LINES = 5;
    const char *mCodeSolution[DUEL_LINES] = {
        "import firewall",
        "firewall.init()",
        "if breach: block()",
        "log('secured')",
        "exit(0)"
    };
    int  mCodeOrder[DUEL_LINES]  = { 2, 4, 0, 3, 1 }; // same scrambled-order pattern as LevelA
    int  mDuelCursor   = 0;
    int  mDuelSelected = -1;
    bool mDuelWon      = false;

public:
    LevelB();
    LevelB(Vector2 origin, const char *bgHexCode);
    ~LevelB();

    void initialise() override;
    void processInput() override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif
