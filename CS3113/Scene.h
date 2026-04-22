#include "Entity.h"

#ifndef SCENE_H
#define SCENE_H

struct GameState
{
    Map    *map         = nullptr;

    Entity  *enemies    = nullptr; // enemy pool for ai's
    int      enemyCount = 0;

    Entity *orbs        = nullptr; // projectile pool
    int     orbCount    = 0;
    Entity *sdCards     = nullptr; // player projectile pool
    int     sdCardCount = 0;
    int     bulletsLeft = 0;

    Music bgm           = {};
    Sound jumpSound     = {};
    Sound shootSound    = {};
    Sound hitSound      = {};
    Sound sdShootSound  = {};

    int nextSceneID     = -1;

    Entity  *towers     = nullptr;
    int      towerCount = 0;

    int      pcHP        = PC_MAX_HP;
    int      currency    = STARTING_CURRENCY;
    Vector2  pcCorePos   = { 0.0f, 0.0f };
    Vector2  pcCannonPos = { 0.0f, 0.0f };

    int      currentWave    = 0;
    int      totalWaves     = 3;
    int      enemiesSpawned = 0;
    int      enemiesKilled  = 0;
    int      waveSize       = 0;
    float    waveTimer      = 0.0f;
    float    spawnInterval  = 1.5f;
    bool     waveActive     = false;

    Entity  *hacker         = nullptr;
    Entity  *pcCore         = nullptr;
    Entity  *pcSlot         = nullptr;
    bool     hackerSpawned  = false;
    bool     duelActive     = false;
    bool     modalActive    = false;
    float    duelTimer      = 0.0f;

    Sound    deathSound     = {};
    Sound    hackerSound    = {};
    Sound    currencySound  = {};
    Sound    pcDamageSound  = {};
    Sound    waveStartSound = {};
    Sound    walkSound      = {};
    Sound    duelSound      = {};
    Sound    virusSound     = {};
    Sound    splitSound     = {};
    Sound    towerSelectSound = {};
    Sound    invalidSound     = {};
    float    walkSoundTimer = 0.0f;
};

class Scene
{
protected:
    GameState mGameState;
    Vector2 mOrigin;
    const char *mBGColourHexCode = "#000000";

public:
    Scene();
    Scene(Vector2 origin, const char *bgHexCode);
    virtual ~Scene() = default;

    virtual void initialise()            = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render()                = 0;
    virtual void shutdown()              = 0;
    virtual void processInput()          {}

    GameState   getState()           const { return mGameState; }
    GameState  *getStatePtr()              { return &mGameState; }
    Vector2     getOrigin()          const { return mOrigin;    }
    const char* getBGColourHexCode() const { return mBGColourHexCode; }
};

#endif
