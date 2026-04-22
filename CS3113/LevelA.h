#include "Scene.h"
#include "ShaderProgram.h"

#ifndef LEVEL_A_H
#define LEVEL_A_H

// Declared in main.cpp
extern ShaderProgram gFXShader;
extern TowerType     gSelectedTower;
extern Texture2D     gHealthBarTexture;

// level a starts simple with an s-curve path

class LevelA : public Scene
{
private:
    // map size
    static constexpr int   COLS      = 20;
    static constexpr int   ROWS      = 12;
    static constexpr float TILE_SIZE = 50.0f;

    // tile legend:
    // 1 = open tile, 2/3 = straight path, 4/5/6/7 = corners, 8 = decor, 9 = pc

    unsigned int mLevelData[COLS * ROWS] = {
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,
        2,2,2,2,2,2,2,2,2,5,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,
        1,1,1,8,1,1,1,1,1,3,1,1,8,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,3,9,1,1,1,1,8,1,1,1,1,
        1,1,1,1,1,1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,3,1,1,1,1,1,1,1,8,1,1,
        1,1,1,1,1,1,1,1,1,4,2,2,2,2,2,2,2,2,2,9,
        1,1,1,1,1,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        1,1,1,1,1,1,1,1,1,1,1,1,1,8,1,1,1,1,1,1,
    };

    // path points enemies walk through
    std::vector<Vector2> mPathWaypoints;

    // pc target position
    Vector2 mPCPosition = {};

    // wave data
    static constexpr int   TOTAL_WAVES = 3;
    static constexpr float BETWEEN_DELAY = 3.0f; // pause before the next wave

    int   mWaveSizes[TOTAL_WAVES]        = { 8, 10, 12 };
    float mSpawnIntervals[TOTAL_WAVES]   = { 2.0f, 1.5f, 1.0f };

    // enemy order for each wave
    EnemyKind mWaveEnemyTypes[TOTAL_WAVES][12] = {
        { KIND_BUG,   KIND_VIRUS, KIND_WORM,  KIND_BUG,   KIND_VIRUS, KIND_BUG,
          KIND_BUG,   KIND_WORM,  NO_ENEMY,   NO_ENEMY,   NO_ENEMY,   NO_ENEMY },
        { KIND_BUG,   KIND_VIRUS, KIND_WORM,  KIND_BUG,   KIND_VIRUS, KIND_WORM,
          KIND_BUG,   KIND_VIRUS, KIND_BUG,   KIND_WORM,  NO_ENEMY,   NO_ENEMY },
        { KIND_BUG,   KIND_VIRUS, KIND_WORM,  KIND_BUG,   KIND_VIRUS, KIND_WORM,
          KIND_BUG,   KIND_VIRUS, KIND_BUG,   KIND_WORM,  KIND_VIRUS, KIND_WORM }
    };

    int       mWaveState = 0;
    float     mWaveStateTimer = 0.0f;
    bool      mAwaitingWaveStart = false;
    bool      mShowSafePopup     = false;
    int       mPendingSceneID    = -1;

    // hacker duel setup
    static constexpr float DUEL_TIME      = 30.0f;
    static constexpr float HACKER_SPEED   = 134.0f;

    // code lines the player has to sort
    static constexpr int DUEL_LINES = 5;
    const char *mCodeSolution[DUEL_LINES] = {
        "if (firewall.active()) {",
        "    encrypt(packet);",
        "    scan(payload);",
        "    transmit(packet);",
        "}"
    };
    int   mCodeOrder[DUEL_LINES]     = { 3, 0, 4, 1, 2 }; // scrambled order
    int   mDuelCursor    = 0;  // highlighted line
    int   mDuelSelected  = -1; // picked-up line
    bool  mDuelWon       = false;

    public:
    LevelA();
    LevelA(Vector2 origin, const char *bgHexCode);
    ~LevelA();

    void initialise() override;
    void processInput() override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif
