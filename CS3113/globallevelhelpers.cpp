#include "globallevelhelpers.h"

static const std::vector<int>& sixBySixContinuousFrames()
{
    //Kinda weird concept but 3 of my sprite sheets are 6x6 with
    //continuous frames for animation so it's helpful to have
    static const std::vector<int> frames = []() {
        std::vector<int> result(36);
        for (int i = 0; i < 36; i++) result[i] = i;
        return result;
    }();
    return frames;
}

static std::map<Direction, std::vector<int>> sixBySixContinuousAtlas()
{
    // bugs, worms, and the hacker all use a continuous atlas
    const std::vector<int> &frames = sixBySixContinuousFrames();
    return {
        { IDLE_DIR, frames },
    };
}

static void playLoadedSound(Sound sound)
{
    if (sound.frameCount > 0) PlaySound(sound);
}

static Sound loadEffect(const char *path, float volume)
{
    Sound sound = LoadSound(path);
    if (sound.frameCount > 0) SetSoundVolume(sound, volume);
    return sound;
}

static void preloadEnemyTexture(Entity *enemy, EnemyKind kind)
{
    // load the sprite data once so spawning new stuff can just reactivate a slot
    enemy->setEnemyKind(kind);

    switch (kind)
    {
    case KIND_BUG:
        enemy->setTexture("assets/game/beetle_run_sheet.png");
        enemy->setTextureType(ATLAS);
        enemy->setSpriteSheetDimensions({6.0f, 6.0f});
        enemy->setAnimationAtlas(sixBySixContinuousAtlas());
        enemy->setFrameSpeed(18);
        enemy->setDirection(IDLE_DIR);
        break;
    case KIND_VIRUS:
        enemy->setTexture("assets/game/virus_enemy.png");
        enemy->setTextureType(SINGLE);
        break;
    case KIND_MALWARE:
        enemy->setTexture("assets/game/malware.png");
        enemy->setTextureType(SINGLE);
        break;
    case KIND_WORM:
        enemy->setTexture("assets/game/worm.png");
        enemy->setTextureType(ATLAS);
        enemy->setSpriteSheetDimensions({6.0f, 6.0f});
        enemy->setAnimationAtlas(sixBySixContinuousAtlas());
        enemy->setFrameSpeed(18);
        enemy->setDirection(IDLE_DIR);
        break;
    default:
        break;
    }
}

static void prepareEnemy(Entity *enemy, EnemyKind kind)
{
    // base reset every pooled enemy gets before its setup
    enemy->setAIType(PATHWALKER);
    enemy->setEntityType(NPC);
    enemy->setAcceleration({0.0f, 0.0f});
    enemy->setEnemyKind(kind);
    enemy->setAngle(0.0f);
    enemy->setColliderDimensions({20.0f, 20.0f});
}

static void configureBugEnemy(Entity *enemy, const std::vector<Vector2> &waypoints, int speed)
{
    //bugs are the standard path enemies
    enemy->setDirection(RIGHT);
    enemy->setScale({48.0f, 34.0f});
    enemy->setColliderDimensions({30.0f, 20.0f});
    enemy->setSpeed(speed);
    enemy->setHP(2);
    enemy->setWaypoints(waypoints);
}

static void configureVirusEnemy(GameState &gameState,
                                Entity *enemy,
                                int enemiesSpawned,
                                int speed,
                                float spawnRadius)
{
    // viruses spawn around the heart and spiral inward
    enemy->setScale({26.0f, 26.0f});
    enemy->setColliderDimensions({24.0f, 24.0f});
    enemy->setAIType(VIRUS);
    enemy->setSpeed(speed);
    enemy->setHP(1);

    (void)enemiesSpawned;
    Vector2 heartPos = gameState.map->tileCenter(10, 6);

    //all viruses spawn directly above the heart and spiral ai does the math
    Vector2 virusSpawn = {
        heartPos.x,
        heartPos.y - spawnRadius
    };
    enemy->setPosition(virusSpawn);
    enemy->setTargetPos(heartPos);
    Direction dir;
    if (virusSpawn.x >= heartPos.x) {
        dir = LEFT;
    } else {
        dir = RIGHT;
    }
    enemy->setDirection(dir);
}

static void configureMalwareEnemy(Entity *enemy, const std::vector<Vector2> &waypoints, int speed, int hp)
{
    // malware is slower, tougher, and can split later
    enemy->setScale({60.0f, 33.0f});
    enemy->setColliderDimensions({42.0f, 24.0f});
    enemy->setSpeed(speed);
    enemy->setHP(hp);
    enemy->setMalwareStage(0);
    enemy->setWaypoints(waypoints);
}

static void configureWormEnemy(Entity *enemy, const std::vector<Vector2> &waypoints, int speed, int hp)
{
    // worms keep to the path but use their own sprite and hitbox
    enemy->setScale({61.898f, 22.0f});
    enemy->setColliderDimensions({61.898f, 22.0f});
    enemy->setSpeed(speed);
    enemy->setHP(hp);
    enemy->setWaypoints(waypoints);
}

static void configureHackerEnemy(Entity *hacker, int speed)
{
    // the hacker is a one-off boss entity
    hacker->setDirection(IDLE_DIR);
    hacker->setScale({78.0f, 62.0f});
    hacker->setColliderDimensions({36.0f, 50.0f});
    hacker->setAIType(BOSS_EVASIVE);
    hacker->setEntityType(NPC);
    hacker->setEnemyKind(KIND_HACKER);
    hacker->setSpeed(speed);
    hacker->setAcceleration({0.0f, 0.0f});
}

static void spawnMalwareChildren(GameState &gameState,
                                 const Vector2 &deathPos,
                                 int parentWaypoint,
                                 int parentMalwareStage,
                                 int childSpeed,
                                 const std::vector<Vector2> &waypoints)
{
    // malware splits into two smaller copies, but ONLY twice total
    if (parentMalwareStage >= 2) return;

    int childStage = parentMalwareStage + 1;
    int spawned = 0;
    for (int s = 0; s < gameState.enemyCount && spawned < 2; s++)
    {
        if (gameState.enemies[s].isActive()) continue;
        Entity *child = &gameState.enemies[s];
        if (child->getEnemyKind() != KIND_MALWARE) continue;

        child->setAIType(PATHWALKER);
        child->setEntityType(NPC);
        child->setAcceleration({0.0f, 0.0f});
        child->setEnemyKind(KIND_MALWARE);
        child->setMalwareStage(childStage);
        child->setSpeed(childSpeed);
        child->setAngle(0.0f);
        child->activate();

        if (childStage == 1)
        {
            child->setScale({38.0f, 21.0f});
            child->setColliderDimensions({27.0f, 15.0f});
            child->setHP(4);
        }
        else
        {
            child->setScale({24.0f, 13.0f});
            child->setColliderDimensions({18.0f, 10.0f});
            child->setHP(2);
        }

        float offsetX;
        if (spawned == 0) {
            offsetX = -18.0f;
        } else {
            offsetX = 18.0f;
        }
        Vector2 offset = { offsetX, 0.0f };
        child->setPosition(Vector2Add(deathPos, offset));
        child->setWaypoints(waypoints);
        child->setCurrentWaypoint(parentWaypoint);
        spawned++;
    }

    if (spawned > 0) playLoadedSound(gameState.splitSound);
}

static void spawnWaveEnemy(GameState &gameState,
                           const std::vector<Vector2> &waypoints,
                           EnemyKind kind,
                           int bugSpeed,
                           int virusSpeed,
                           float virusSpawnRadius,
                           int malwareSpeed,
                           int malwareHP,
                           int wormSpeed,
                           int wormHP)
{
    //find an inactive slot of the right type and activate
    if (kind == NO_ENEMY) return;

    for (int i = 0; i < gameState.enemyCount; i++)
    {
        if (gameState.enemies[i].isActive()) continue;
        if (gameState.enemies[i].getEnemyKind() != kind) continue;

        Entity *enemy = &gameState.enemies[i];
        prepareEnemy(enemy, kind);

        switch (kind)
        {
        case KIND_BUG:
            configureBugEnemy(enemy, waypoints, bugSpeed);
            break;
        case KIND_VIRUS:
            configureVirusEnemy(gameState, enemy, gameState.enemiesSpawned, virusSpeed, virusSpawnRadius);
            break;
        case KIND_MALWARE:
            configureMalwareEnemy(enemy, waypoints, malwareSpeed, malwareHP);
            break;
        case KIND_WORM:
            configureWormEnemy(enemy, waypoints, wormSpeed, wormHP);
            break;
        default:
            return;
        }

        if (kind != KIND_VIRUS)
        {
            // path enemies always start at waypoint 0
            enemy->setPosition(waypoints[0]);
            enemy->setWaypoints(waypoints);
        }

        enemy->activate();
        if (kind == KIND_VIRUS) playLoadedSound(gameState.virusSound);
        gameState.enemiesSpawned++;
        return;
    }
}

static void spawnHacker(GameState &gameState, Vector2 spawnPos, Vector2 targetPos, int speed)
{
    // levels share one hacker too
    if (gameState.hacker == nullptr) return;

    configureHackerEnemy(gameState.hacker, speed);
    gameState.hacker->setPosition(spawnPos);
    gameState.hacker->setTargetPos(targetPos);
    gameState.hacker->activate();
    gameState.hackerSpawned = true;

    playLoadedSound(gameState.hackerSound);
}

void resetSharedLevelState(GameState &gameState,
                           bool &awaitingWaveStart,
                           bool &showSafePopup,
                           int &pendingSceneID,
                           int initialWaveSize,
                           float duelTime)
{
    // reset the wave, tower, and duel state for a fresh level load
    gameState.nextSceneID    = -1;
    gameState.pcHP           = PC_MAX_HP;
    gameState.currency       = STARTING_CURRENCY;
    gameState.currentWave    = 0;
    gameState.totalWaves     = 3;
    gameState.enemiesSpawned = 0;
    gameState.enemiesKilled  = 0;
    gameState.waveSize       = initialWaveSize;
    gameState.waveTimer      = 0.0f;
    gameState.spawnInterval  = 1.5f;
    gameState.waveActive     = false;
    gameState.hackerSpawned  = false;
    gameState.duelActive     = false;
    gameState.modalActive    = false;
    gameState.duelTimer      = duelTime;
    gameState.walkSoundTimer = 0.0f;
    awaitingWaveStart        = true;
    showSafePopup            = false;
    pendingSceneID           = -1;
}

void resetDuelState(const int *scramble,
                    int lineCount,
                    int codeOrder[],
                    int &duelCursor,
                    int &duelSelected,
                    bool &duelWon)
{
    // restore the duel list each time the level restarts
    duelCursor = 0;
    duelSelected = -1;
    duelWon = false;

    // copy the scramble so each level gets its own starting puzzle
    for (int i = 0; i < lineCount; i++) codeOrder[i] = scramble[i];
}

struct EnemyPoolConfig
{
    int bugs;
    int viruses;
    int worms;
    int malware;
};

static EnemyPoolConfig getEnemyPoolConfig(int levelSceneID)
{
    // size the pool for each level's biggest wave
    switch (levelSceneID)
    {
    case SCENE_LEVELA:
        // level a never uses malware
        return { 4, 4, 4, 0 };

    case SCENE_LEVELB:
        // level b adds malware, so leave room for splits
        return { 3, 4, 4, 12 };

    case SCENE_LEVELC:
        // level c needs the biggest pool
        return { 4, 4, 4, 16 };

    default:
        //if anything fails just use C's
        return { 4, 4, 4, 16 };
    }
}

void initialiseEnemyPool(GameState &gameState, int levelSceneID)
{
    //preload enemies
    EnemyPoolConfig poolConfig = getEnemyPoolConfig(levelSceneID);
    std::vector<EnemyKind> preloadKinds;
    preloadKinds.reserve(poolConfig.bugs + poolConfig.viruses +
                         poolConfig.worms + poolConfig.malware);

    auto appendKinds = [&preloadKinds](EnemyKind kind, int count)
    {
        for (int i = 0; i < count; i++) preloadKinds.push_back(kind);
    };

    appendKinds(KIND_BUG, poolConfig.bugs);
    appendKinds(KIND_VIRUS, poolConfig.viruses);
    appendKinds(KIND_WORM, poolConfig.worms);
    appendKinds(KIND_MALWARE, poolConfig.malware);

    gameState.enemyCount = (int)preloadKinds.size();
    gameState.enemies    = new Entity[gameState.enemyCount];
    for (int i = 0; i < gameState.enemyCount; i++)
    {
        preloadEnemyTexture(&gameState.enemies[i], preloadKinds[i]);
        gameState.enemies[i].deactivate();
    }
}

void initialiseTowerPool(GameState &gameState)
{
    // tower slots stay empty until the player places one
    gameState.towerCount = MAX_TOWERS;
    gameState.towers     = new Entity[MAX_TOWERS];
    for (int i = 0; i < MAX_TOWERS; i++) gameState.towers[i].deactivate();
}

void initialiseOrbPool(GameState &gameState)
{
    // tower shots are pooled for reuse
    gameState.orbCount = 45;
    gameState.orbs     = new Entity[gameState.orbCount];
    for (int i = 0; i < gameState.orbCount; i++)
    {
        int orbFrame = 0;
        if (i >= 30) orbFrame = 2;
        else if (i >= 15) orbFrame = 1;

        gameState.orbs[i].setTexture("assets/game/orbs.png");
        gameState.orbs[i].setTextureType(ATLAS);
        gameState.orbs[i].setSpriteSheetDimensions({1.0f, 3.0f});
        gameState.orbs[i].setAnimationAtlas({ { RIGHT, { orbFrame } } });
        gameState.orbs[i].setDirection(RIGHT);
        gameState.orbs[i].setScale({10.0f, 8.0f});
        gameState.orbs[i].setColliderDimensions({10.0f, 8.0f});
        gameState.orbs[i].setColor(WHITE);
        gameState.orbs[i].setProjectileDamage(1);
        gameState.orbs[i].setEntityType(NONE);
        gameState.orbs[i].deactivate();
    }
}

void initialiseSDCardPool(GameState &gameState)
{
    //SDcard shooter has its own pool
    gameState.sdCardCount = 10;
    gameState.sdCards     = new Entity[gameState.sdCardCount];
    for (int i = 0; i < gameState.sdCardCount; i++)
    {
        gameState.sdCards[i].setTexture("assets/game/sd_card.png");
        gameState.sdCards[i].setTextureType(SINGLE);
        gameState.sdCards[i].setScale({80.0f, 60.0f});
        gameState.sdCards[i].setColliderDimensions({24.0f, 10.0f});
        gameState.sdCards[i].setColor(WHITE);
        gameState.sdCards[i].setProjectileDamage(1);
        gameState.sdCards[i].setEntityType(NONE);
        gameState.sdCards[i].deactivate();
    }
}

void initialiseHackerPool(GameState &gameState)
{
    // the hacker is spawned later, so just preload it here
    gameState.hacker = new Entity();
    gameState.hacker->setTexture("assets/game/hacker_run_sheet.png");
    gameState.hacker->setTextureType(ATLAS);
    gameState.hacker->setSpriteSheetDimensions({6.0f, 6.0f});
    gameState.hacker->setAnimationAtlas(sixBySixContinuousAtlas());
    gameState.hacker->setFrameSpeed(12);
    gameState.hacker->deactivate();
}

void initialisePCCore(GameState &gameState,
                      const Vector2 &corePos,
                      const Vector2 &cannonPos,
                      const char *texturePath)
{
    // store the pc and cannon position for levels
    gameState.pcCorePos = corePos;
    gameState.pcCannonPos = cannonPos;

    // the pc core is just a static entity for drawing
    gameState.pcCore = new Entity();
    gameState.pcCore->setPosition(gameState.pcCorePos);
    gameState.pcCore->setScale({164.0f, 100.0f});
    gameState.pcCore->setColliderDimensions({110.0f, 80.0f});
    gameState.pcCore->setEntityType(NONE);
    gameState.pcCore->setTexture(texturePath);
    gameState.pcSlot = nullptr;
}

void loadLevelAudio(GameState &gameState, const char *musicPath)
{
    gameState.bgm = LoadMusicStream(musicPath);
    if (gameState.bgm.frameCount > 0)
    {
        gameState.bgm.looping = true;
        SetMusicVolume(gameState.bgm, 0.28f);
        PlayMusicStream(gameState.bgm);
    }

    gameState.jumpSound      = loadEffect("assets/game/sfx_tower_place.wav",  0.55f);
    gameState.shootSound     = loadEffect("assets/game/sfx_tower_shoot.wav",  0.23f);
    gameState.sdShootSound   = loadEffect("assets/game/sfx_sd_shoot.wav",     0.35f);
    gameState.hitSound       = loadEffect("assets/game/sfx_enemy_hit.wav",    0.25f);
    gameState.deathSound     = loadEffect("assets/game/sfx_enemy_defeat.wav", 0.34f);
    gameState.hackerSound    = loadEffect("assets/game/sfx_hacker_alert.wav", 0.48f);
    gameState.currencySound  = loadEffect("assets/game/sfx_currency.wav",     0.36f);
    gameState.pcDamageSound  = loadEffect("assets/game/sfx_pc_damage.wav",    0.42f);
    gameState.waveStartSound = loadEffect("assets/game/sfx_wave_start.wav",   0.38f);
    gameState.walkSound      = loadEffect("assets/game/sfx_enemy_walk.wav",   0.18f);
    gameState.duelSound      = loadEffect("assets/game/sfx_duel_move.wav",    0.25f);
    gameState.virusSound     = loadEffect("assets/game/sfx_virus_spawn.wav",  0.36f);
    gameState.splitSound     = loadEffect("assets/game/sfx_malware_split.wav", 0.38f);
    gameState.towerSelectSound = loadEffect("assets/game/sfx_tower_select.wav", 0.35f);
    gameState.invalidSound   = loadEffect("assets/game/sfx_invalid_place.wav", 0.42f);
}

bool updateCommonLevelState(GameState &gameState, float dt)
{
    if (gameState.bgm.frameCount > 0) UpdateMusicStream(gameState.bgm);
    if (gameState.nextSceneID != -1) return true;

    if (gameState.duelActive)
    {
        // duel timer keeps counting down while the puzzle is open
        gameState.duelTimer -= dt;
        if (gameState.duelTimer <= 0.0f) gameState.nextSceneID = SCENE_LOSE;
        return true;
    }

    return false;
}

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
                     int hackerSpeed)
{
    switch (waveState)
    {
    case BETWEEN_WAVES:
        //wait until player clicks enter
        if (awaitingWaveStart) break;
        // reset the spawn counters for the next wave
        playLoadedSound(gameState.waveStartSound);
        gameState.enemiesSpawned = 0;
        gameState.waveSize       = waveSizes[gameState.currentWave];
        gameState.spawnInterval  = spawnIntervals[gameState.currentWave];
        gameState.waveTimer      = 0.0f;
        waveState                = SPAWNING;
        break;

    case SPAWNING:
        gameState.waveTimer += dt;
        if (gameState.waveTimer >= gameState.spawnInterval)
        {
            gameState.waveTimer = 0.0f;
            int wave = gameState.currentWave;
            int idx  = gameState.enemiesSpawned;
            // waveEnemyTypes is a flat array
            if (idx < waveSizes[wave])
            {
                spawnWaveEnemy(gameState,
                               waypoints,
                               waveEnemyTypes[wave * waveStride + idx],
                               spawnTuning.bugSpeed,
                               spawnTuning.virusSpeed,
                               spawnTuning.virusSpawnRadius,
                               spawnTuning.malwareSpeed,
                               spawnTuning.malwareHP,
                               spawnTuning.wormSpeed,
                               spawnTuning.wormHP);
            }
        }
        //once every enemy spawned wait for cleanup
        if (gameState.enemiesSpawned >= gameState.waveSize) waveState = WAITING_CLEAR;
        break;

    case WAITING_CLEAR:
    {
        // only move on once every active enemy is gone
        bool anyActive = false;
        for (int i = 0; i < gameState.enemyCount; i++)
        {
            if (gameState.enemies[i].isActive())
            {
                anyActive = true;
                break;
            }
        }

        if (!anyActive)
        {
            //more money!
            gameState.currency += CURRENCY_WAVE_BONUS;
            playLoadedSound(gameState.currencySound);
            gameState.currentWave++;
            if (gameState.currentWave < totalWaves)
            {
                // go back to the between-wave prompt
                waveStateTimer = betweenDelay;
                awaitingWaveStart = true;
                waveState = BETWEEN_WAVES;
            }
            else
            {
                // final normal wave is done, so bring in the hacker
                Vector2 spawnPos = { 30.0f, 30.0f };
                Vector2 heartPos = gameState.map->tileCenter(10, 6);
                spawnHacker(gameState, spawnPos, heartPos, hackerSpeed);
                waveState = HACKER_PHASE;
            }
        }
        break;
    }

    case HACKER_PHASE:
        // hacker keeps moving until clicked or until it reaches the heart
        if (gameState.hacker != nullptr && gameState.hacker->isActive())
        {
            gameState.hacker->update(dt, nullptr, nullptr, nullptr, 0);
            Vector2 heartPos = gameState.map->tileCenter(10, 6);
            //touching heart == die
            if (Vector2Distance(gameState.hacker->getPosition(), heartPos) < 30.0f)
            {
                playLoadedSound(gameState.pcDamageSound);
                gameState.nextSceneID = SCENE_LOSE;
            }
        }
        break;

    case DUEL_STATE:
        break;
    }
}

void updateActiveEnemies(GameState &gameState, float dt)
{
    // non-projectile enemies just run their own ai update
    bool anyWalkingEnemy = false;
    for (int i = 0; i < gameState.enemyCount; i++)
    {
        if (!gameState.enemies[i].isActive()) continue;
        gameState.enemies[i].update(dt, nullptr, nullptr, nullptr, 0);
        EnemyKind kind = gameState.enemies[i].getEnemyKind();
        if (kind == KIND_BUG || kind == KIND_MALWARE || kind == KIND_WORM)
        {
            anyWalkingEnemy = true;
        }
    }

    if (gameState.walkSound.frameCount > 0)
    {
        if (anyWalkingEnemy)
        {
            gameState.walkSoundTimer -= dt;
            if (gameState.walkSoundTimer <= 0.0f)
            {
                playLoadedSound(gameState.walkSound);
                gameState.walkSoundTimer = 0.46f;
            }
        }
        else
        {
            gameState.walkSoundTimer = 0.0f;
        }
    }
}

bool updateVirusEnemies(GameState &gameState, float dt, const VirusMotionTuning &tuning)
{
    (void)dt;
    // push this level's tuning into AIVirus before the next updateActiveEnemies call
    Entity::setVirusMotionTuning(tuning.outerRadiusThreshold,
                                  tuning.outerCollapseSpeed,
                                  tuning.innerCollapseSpeed,
                                  tuning.angularVelocity);
    // viruses are special because touching the heart is instant loss
    for (int i = 0; i < gameState.enemyCount; i++)
    {
        Entity *enemy = &gameState.enemies[i];
        if (!enemy->isActive() || enemy->getEnemyKind() != KIND_VIRUS) continue;

        Vector2 heartPos = gameState.map->tileCenter(10, 6);
        float contactRadius = (enemy->getColliderDimensions().x * 0.5f) + 10.0f;
        if (Vector2Distance(heartPos, enemy->getPosition()) < contactRadius)
        {
            playLoadedSound(gameState.pcDamageSound);
            gameState.nextSceneID = SCENE_LOSE;
            return true;
        }
    }

    return false;
}

void updateTowers(GameState &gameState, float dt)
{
    // towers use the same entity update then AIActivate as the other AI's
    for (int i = 0; i < gameState.towerCount; i++)
    {
        Entity &tower = gameState.towers[i];
        if (!tower.isActive()) continue;
        tower.update(dt, nullptr, nullptr, gameState.enemies, gameState.enemyCount);
        if (!tower.consumeFireRequest()) continue;

        // default values are for firewall
        Color shotColor = ORANGE;
        Vector2 shotSize = { 10.0f, 10.0f };
        int shotSpeed = 520;
        int shotDamage = 1;
        int orbStart = 0;
        int orbEnd   = 15;

        
        if (tower.getTowerKind() == ENCRYPTION_T)
        {
            shotColor = SKYBLUE;
            shotSize = { 12.0f, 12.0f };
            shotSpeed = 540;
            shotDamage = 2;
            orbStart = 30;
            orbEnd   = 45;
        }
        else if (tower.getTowerKind() == SCANNER_T)
        {
            // scanner shots are stronger and use the middle orb set
            shotColor = WHITE;
            shotSize = { 14.0f, 14.0f };
            shotSpeed = 560;
            shotDamage = 4;
            orbStart = 15;
            orbEnd   = 30;
        }

        // each tower type has part of the orb pool
        for (int k = orbStart; k < orbEnd; k++)
        {
            if (gameState.orbs[k].isActive()) continue;

            Vector2 towerPosition = tower.getPosition();
            Vector2 targetPosition = tower.getTargetPos();
            float dx = targetPosition.x - towerPosition.x;
            float dy = targetPosition.y - towerPosition.y;
            float magnitude = sqrtf(dx * dx + dy * dy);
            // if the target disappeared (probably by dying), do not fire
            if (magnitude <= 0.001f) break;

            Vector2 direction = { dx / magnitude, dy / magnitude };
            // stamp the pooled orb with this shot's values
            gameState.orbs[k].setPosition(tower.getPosition());
            gameState.orbs[k].setMovement(direction);
            gameState.orbs[k].setSpeed(shotSpeed);
            gameState.orbs[k].setAcceleration({0.0f, 0.0f});
            gameState.orbs[k].setScale(shotSize);
            gameState.orbs[k].setColliderDimensions(shotSize);
            gameState.orbs[k].setColor(shotColor);
            gameState.orbs[k].setAngle(0.0f);
            gameState.orbs[k].setProjectileDamage(shotDamage);
            gameState.orbs[k].setTowerKind(tower.getTowerKind());
            gameState.orbs[k].activate();
            // cooldown starts over after a successful shot
            tower.resetFireTimer();

            playLoadedSound(gameState.shootSound);
            break;
        }
    }
}

void updateProjectilePool(Entity *projectiles, int projectileCount, float dt)
{
    // projectiles move straight then despawn off-screen
    for (int i = 0; i < projectileCount; i++)
    {
        if (!projectiles[i].isActive()) continue;

        Vector2 pos = projectiles[i].getPosition();
        Vector2 dir = projectiles[i].getMovement();
        float speed = (float)projectiles[i].getSpeed();
        pos.x += dir.x * speed * dt;
        pos.y += dir.y * speed * dt;
        projectiles[i].setPosition(pos);

        if (pos.x < -50 || pos.x > SCREEN_WIDTH + 50 ||
            pos.y < -50 || pos.y > SCREEN_HEIGHT + 50)
            projectiles[i].deactivate();
    }
}

void checkProjectileHits(GameState &gameState,
                         Entity *projectiles,
                         int projectileCount,
                         int malwareChildSpeed,
                         const std::vector<Vector2> &waypoints)
{
    // test every projectile against every enemy
    for (int i = 0; i < projectileCount; i++)
    {
        if (!projectiles[i].isActive()) continue;

        Vector2 projectilePos = projectiles[i].getPosition();
        Vector2 projectileDim = projectiles[i].getColliderDimensions();
        for (int j = 0; j < gameState.enemyCount; j++)
        {
            Entity *enemy = &gameState.enemies[j];
            if (!enemy->isActive()) continue;

            Vector2 enemyPos = enemy->getPosition();
            Vector2 enemyDim = enemy->getColliderDimensions();
            int damage = projectiles[i].getProjectileDamage();
            TowerType sourceTower = projectiles[i].getTowerKind();

            // regular towers cannot hit viruses
            if (enemy->getEnemyKind() == KIND_VIRUS &&
                sourceTower != SCANNER_T && sourceTower != NO_TOWER_T) continue;
            // scanner towers only care about viruses
            if (sourceTower == SCANNER_T && enemy->getEnemyKind() != KIND_VIRUS) continue;

            if (!isColliding(&projectilePos, &projectileDim, &enemyPos, &enemyDim)) continue;

            // cache malware state before damage in case it splits on death
            bool malwareWillDie = (enemy->getEnemyKind() == KIND_MALWARE &&
                                   enemy->getHP() - damage <= 0);
            int parentMalwareStage = enemy->getMalwareStage();
            Vector2 deathPos = enemy->getPosition();
            int parentWaypoint = enemy->getCurrentWaypoint();

            playLoadedSound(gameState.hitSound);
            enemy->takeDamage(damage);
            // one projectile only gets one hit
            projectiles[i].deactivate();

            if (!enemy->isActive())
            {
                if (malwareWillDie)
                {
                    // dead malware can split into smaller pieces
                    spawnMalwareChildren(gameState,
                                         deathPos,
                                         parentWaypoint,
                                         parentMalwareStage,
                                         malwareChildSpeed,
                                         waypoints);
                }

                // reward the player for the kill
                gameState.currency += CURRENCY_PER_KILL;
                gameState.enemiesKilled++;
                playLoadedSound(gameState.deathSound);
            }
            break;
        }
    }
}

bool checkEnemiesReachedPC(GameState &gameState)
{
    // path enemies that reach the last waypoint damage the pc
    for (int i = 0; i < gameState.enemyCount; i++)
    {
        Entity *enemy = &gameState.enemies[i];
        if (!enemy->isActive() || !enemy->reachedEnd()) continue;

        if (enemy->getEnemyKind() == KIND_VIRUS)
        {
            // viruses reaching the heart is instant loss
            playLoadedSound(gameState.pcDamageSound);
            gameState.nextSceneID = SCENE_LOSE;
            return true;
        }

        // everyone else chips away at pc hp
        gameState.pcHP--;
        enemy->deactivate();
        gameState.enemiesKilled++;
        playLoadedSound(gameState.pcDamageSound);
        if (gameState.pcHP <= 0)
        {
            gameState.nextSceneID = SCENE_LOSE;
            return true;
        }
    }

    return false;
}

void handleDuelInput(GameState &gameState,
                     bool &showSafePopup,
                     int &pendingSceneID,
                     int codeOrder[],
                     int lineCount,
                     int &duelCursor,
                     int &duelSelected,
                     bool &duelWon,
                     int nextSceneID)
{
    if (!gameState.duelActive || duelWon) return;

    // first enter just picks up a line
    if (duelSelected == -1)
    {
        bool sounded = false;
        if (IsKeyPressed(KEY_UP))
        {
            duelCursor = (duelCursor - 1 + lineCount) % lineCount;
            sounded = true;
        }
        if (IsKeyPressed(KEY_DOWN))
        {
            duelCursor = (duelCursor + 1) % lineCount;
            sounded = true;
        }
        if (IsKeyPressed(KEY_ENTER))
        {
            duelSelected = duelCursor;
            sounded = true;
        }
        if (sounded) playLoadedSound(gameState.duelSound);
        return;
    }

    // once a line is selected, up and down swap it through the list
    bool cuePlayed = false;
    if (IsKeyPressed(KEY_UP) && duelSelected > 0)
    {
        int temp = codeOrder[duelSelected];
        codeOrder[duelSelected] = codeOrder[duelSelected - 1];
        codeOrder[duelSelected - 1] = temp;
        duelSelected--;
        duelCursor = duelSelected;
        cuePlayed = true;
    }
    if (IsKeyPressed(KEY_DOWN) && duelSelected < lineCount - 1)
    {
        int temp = codeOrder[duelSelected];
        codeOrder[duelSelected] = codeOrder[duelSelected + 1];
        codeOrder[duelSelected + 1] = temp;
        duelSelected++;
        duelCursor = duelSelected;
        cuePlayed = true;
    }
    if (IsKeyPressed(KEY_ENTER))
    {
        // second enter drops the line and checks the answer
        duelSelected = -1;
        cuePlayed = true;
        bool correct = true;
        for (int i = 0; i < lineCount; i++)
        {
            if (codeOrder[i] != i)
            {
                correct = false;
                break;
            }
        }
        if (correct)
        {
            // winning the duel opens the safe popup first
            duelWon = true;
            gameState.duelActive = false;
            gameState.modalActive = true;
            showSafePopup = true;
            pendingSceneID = nextSceneID;
            playLoadedSound(gameState.currencySound);
        }
    }
    if (cuePlayed) playLoadedSound(gameState.duelSound);
}

void handleProgressionInput(GameState &gameState,
                            bool &awaitingWaveStart,
                            bool &showSafePopup,
                            int &pendingSceneID,
                            int waveState)
{
    if (showSafePopup)
    {
        // the safe popup blocks everything until dismissed
        if (IsKeyPressed(KEY_ENTER))
        {
            showSafePopup = false;
            gameState.modalActive = false;
            gameState.nextSceneID = pendingSceneID;
            pendingSceneID = -1;
        }
        return;
    }

    // between waves, enter starts the next one
    if (waveState == BETWEEN_WAVES && awaitingWaveStart && IsKeyPressed(KEY_ENTER))
    {
        awaitingWaveStart = false;
    }
}

void renderCenteredText(const char *text, int y, int fontSize, Color colour)
{
    DrawText(text,
             SCREEN_WIDTH / 2 - MeasureText(text, fontSize) / 2,
             y,
             fontSize,
             colour);
}

void renderTowers(GameState &gameState)
{
    for (int i = 0; i < gameState.towerCount; i++)
    {
        if (!gameState.towers[i].isActive()) continue;
        gameState.towers[i].render();
    }
}

void renderEnemyPool(GameState &gameState)
{
    // draw every active enemy slot
    for (int i = 0; i < gameState.enemyCount; i++)
    {
        if (!gameState.enemies[i].isActive()) continue;
        gameState.enemies[i].render();
    }
}

void renderProjectilePool(Entity *projectiles, int projectileCount)
{
    // draw every active projectile slot
    for (int i = 0; i < projectileCount; i++)
    {
        if (!projectiles[i].isActive()) continue;
        projectiles[i].render();
    }
}

void renderHacker(GameState &gameState)
{
    if (gameState.hacker == nullptr || !gameState.hacker->isActive()) return;

    //head was getting cut off so had to move up a bit
    Vector2 basePosition = gameState.hacker->getPosition();
    Vector2 renderPosition = { basePosition.x, basePosition.y + 8.0f };
    gameState.hacker->setPosition(renderPosition);
    gameState.hacker->render();

    gameState.hacker->setPosition(basePosition);
}

void renderHUD(const GameState &gameState,
               int totalWaves,
               int waveState,
               float waveStateTimer,
               bool awaitingWaveStart,
               const HUDRenderConfig &config)
{
    (void)waveStateTimer;

    // wave text swaps to boss after the last regular wave
    char waveBuf[32];
    if (config.showBossWaveLabel && gameState.currentWave >= totalWaves)
        snprintf(waveBuf, sizeof(waveBuf), "WAVE: BOSS");
    else
        snprintf(waveBuf, sizeof(waveBuf), "WAVE %d/%d", gameState.currentWave + 1, totalWaves);
    DrawText(waveBuf, 10, 8, 18, GREEN);

    DrawText("PC:", 220, 8, 18, GREEN);
    if (gHealthBarTexture.id != 0)
    {
        // health bar picks one frame from the spritesheet based on pc hp
        constexpr float BAR_X = 255.0f;
        constexpr float BAR_Y = 6.0f;
        constexpr float BAR_SCALE = 1.7f;
        constexpr float FRAME_W = 78.0f;
        constexpr float FRAME_H = 21.0f;
        constexpr float FRAME_START_X = 105.0f;
        constexpr float FRAME_Y = 36.0f;
        constexpr float FRAME_STEP = 96.0f;
        constexpr int FRAME_COUNT = 10;

        int frameIndex = (int)roundf(((float)gameState.pcHP / (float)PC_MAX_HP) * (FRAME_COUNT - 1));
        if (frameIndex < 0) frameIndex = 0;
        if (frameIndex > FRAME_COUNT - 1) frameIndex = FRAME_COUNT - 1;

        Rectangle src = {
            FRAME_START_X + FRAME_STEP * frameIndex,
            FRAME_Y,
            FRAME_W,
            FRAME_H
        };
        Rectangle dst = {
            BAR_X,
            BAR_Y,
            FRAME_W * BAR_SCALE,
            FRAME_H * BAR_SCALE
        };
        DrawTexturePro(gHealthBarTexture, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);

        char hpBuf[16];
        snprintf(hpBuf, sizeof(hpBuf), "%d/%d", gameState.pcHP, PC_MAX_HP);
        // number text sits just to the right of the bar
        DrawText(hpBuf, (int)(BAR_X + dst.width + 10.0f), 11, 18, GREEN);
    }
    else
    {
        char hpBuf[16];
        snprintf(hpBuf, sizeof(hpBuf), "%d/%d", gameState.pcHP, PC_MAX_HP);
        DrawText(hpBuf, 255, 11, 18, GREEN);
    }

    char currencyBuf[32];
    snprintf(currencyBuf, sizeof(currencyBuf), "$ %d", gameState.currency);
    // cash stays on the top bar too
    DrawText(currencyBuf, 500, 8, 18, YELLOW);

    // tower hotkey labels show which one is selected
    Color fwColor;
    if (gSelectedTower == FIREWALL_T) {
        fwColor = ORANGE;
    } else {
        fwColor = DARKGRAY;
    }
    DrawText("1=FW", 680, 8, 16, fwColor);

    if (config.showEncryptionTowerLabel) {
        Color encColor;
        if (gSelectedTower == ENCRYPTION_T) {
            encColor = SKYBLUE;
        } else {
            encColor = DARKGRAY;
        }
        DrawText("2=ENC", 720, 8, 16, encColor);
    }

    Color scnColor;
    if (gSelectedTower == SCANNER_T) {
        scnColor = WHITE;
    } else {
        scnColor = DARKGRAY;
    }
    DrawText("3=SCN", 770, 8, 16, scnColor);

    if (config.showBetweenWaveCountdown && waveState == BETWEEN_WAVES && awaitingWaveStart)
    {
        // between-wave prompt sits at the bottom
        char promptBuf[48];
        snprintf(promptBuf, sizeof(promptBuf), "PRESS ENTER TO START WAVE %d",
                 gameState.currentWave + 1);
        renderCenteredText(promptBuf, SCREEN_HEIGHT - 30, 20, GREEN);
    }

    if (waveState == HACKER_PHASE && config.hackerPhasePromptText != nullptr)
    {
        // some levels add a click prompt during hacker phase
        renderCenteredText(config.hackerPhasePromptText,
                           config.hackerPhasePromptY,
                           config.hackerPhasePromptFontSize,
                           RED);
    }
}

void renderSafePopup(bool showSafePopup)
{
    if (!showSafePopup) return;

    // simple popup after winning the duel
    constexpr float PANEL_W = 560.0f;
    float panelH = 180.0f;
    if (gVictoryPopupTexture.id != 0 && gVictoryPopupTexture.width != 0)
    {
        panelH = PANEL_W * ((float)gVictoryPopupTexture.height / (float)gVictoryPopupTexture.width);
    }

    int panelX = (SCREEN_WIDTH - (int)PANEL_W) / 2;
    int panelY = (SCREEN_HEIGHT - (int)panelH) / 2;

    if (gVictoryPopupTexture.id != 0)
    {
        Rectangle src = { 0.0f, 0.0f, (float)gVictoryPopupTexture.width, (float)gVictoryPopupTexture.height };
        Rectangle dst = { (float)panelX, (float)panelY, PANEL_W, panelH };
        DrawTexturePro(gVictoryPopupTexture, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
    }

    renderCenteredText("SYSTEM SAFE", panelY + 34, 34, GREEN);
    renderCenteredText("Hacker neutralized.", panelY + 84, 24, GREEN);
    renderCenteredText("Press Enter to continue", panelY + 129, 22, YELLOW);
}

void renderDuelOverlay(const GameState &gameState,
                       const char *const codeSolution[],
                       int codeOrder[],
                       int lineCount,
                       int duelCursor,
                       int duelSelected,
                       float duelTime)
{
    if (!gameState.duelActive) return;

    // draw the big duel panel over map
    constexpr float PANEL_X = 20.0f;
    constexpr float PANEL_Y = -41.0f;
    constexpr float PANEL_W = 960.0f;
    constexpr float PANEL_H = 552.0f;
    constexpr float TITLE_Y = PANEL_Y + 116.0f;
    constexpr float FIRST_LINE_Y = PANEL_Y + 176.0f;
    constexpr float FOOTER_Y = PANEL_Y + 412.0f;
    constexpr float TIMER_RIGHT_INSET = 150.0f;
    constexpr float TIMER_BOTTOM_INSET = 135.0f;

    if (gLoadingPopupTexture.id != 0)
    {
        Rectangle src = { 0.0f, 0.0f, (float)gLoadingPopupTexture.width, (float)gLoadingPopupTexture.height };
        Rectangle dst = { PANEL_X, PANEL_Y, PANEL_W, PANEL_H };
        DrawTexturePro(gLoadingPopupTexture, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
    }

    renderCenteredText(">> HACKER DUEL - REORDER THE CODE <<", (int)TITLE_Y, 22, GREEN);

    // each row gets its text plus highlight colors for cursor whichever is selected
    for (int i = 0; i < lineCount; i++)
    {
        Color colour;
        if (i == duelCursor) {
            colour = YELLOW;
        } else if (i == duelSelected) {
            colour = LIME;
        } else {
            colour = GREEN;
        }
        const char *marker;
        if (i == duelSelected) {
            marker = ">";
        } else {
            marker = " ";
        }
        char lineBuf[128];
        snprintf(lineBuf, sizeof(lineBuf), "%s %s", marker, codeSolution[codeOrder[i]]);
        DrawText(lineBuf, 120, (int)(FIRST_LINE_Y + i * 40.0f), 20, colour);
    }

    renderCenteredText("UP/DOWN navigate   ENTER pick/drop", (int)FOOTER_Y, 16, DARKGREEN);
    char timeBuf[16];
    snprintf(timeBuf, sizeof(timeBuf), "%.0fs", gameState.duelTimer);
    int timeWidth = MeasureText(timeBuf, 18);
    Color timerColor;
    if (gameState.duelTimer / duelTime > 0.4f) {
        timerColor = RED;
    } else {
        timerColor = MAROON;
    }
    DrawText(timeBuf,
             (int)(PANEL_X + PANEL_W - TIMER_RIGHT_INSET - timeWidth),
             (int)(PANEL_Y + PANEL_H - TIMER_BOTTOM_INSET),
             18,
             timerColor);
}

void shutdownSharedState(GameState &gameState)
{
    if (gameState.enemies != nullptr)
    {
        delete[] gameState.enemies;
        gameState.enemies = nullptr;
        gameState.enemyCount = 0;
    }

    delete[] gameState.towers;
    gameState.towers = nullptr;
    gameState.towerCount = 0;

    delete[] gameState.orbs;
    gameState.orbs = nullptr;
    gameState.orbCount = 0;

    delete[] gameState.sdCards;
    gameState.sdCards = nullptr;
    gameState.sdCardCount = 0;

    delete gameState.hacker;
    gameState.hacker = nullptr;

    delete gameState.pcCore;
    gameState.pcCore = nullptr;

    delete gameState.pcSlot;
    gameState.pcSlot = nullptr;

    delete gameState.map;
    gameState.map = nullptr;

    if (gameState.bgm.frameCount > 0)
    {
        UnloadMusicStream(gameState.bgm);
        gameState.bgm = {};
    }
    if (gameState.jumpSound.frameCount > 0)
    {
        UnloadSound(gameState.jumpSound);
        gameState.jumpSound = {};
    }
    if (gameState.shootSound.frameCount > 0)
    {
        UnloadSound(gameState.shootSound);
        gameState.shootSound = {};
    }
    if (gameState.sdShootSound.frameCount > 0)
    {
        UnloadSound(gameState.sdShootSound);
        gameState.sdShootSound = {};
    }
    if (gameState.hitSound.frameCount > 0)
    {
        UnloadSound(gameState.hitSound);
        gameState.hitSound = {};
    }
    if (gameState.deathSound.frameCount > 0)
    {
        UnloadSound(gameState.deathSound);
        gameState.deathSound = {};
    }
    if (gameState.hackerSound.frameCount > 0)
    {
        UnloadSound(gameState.hackerSound);
        gameState.hackerSound = {};
    }
    if (gameState.currencySound.frameCount > 0)
    {
        UnloadSound(gameState.currencySound);
        gameState.currencySound = {};
    }
    if (gameState.pcDamageSound.frameCount > 0)
    {
        UnloadSound(gameState.pcDamageSound);
        gameState.pcDamageSound = {};
    }
    if (gameState.waveStartSound.frameCount > 0)
    {
        UnloadSound(gameState.waveStartSound);
        gameState.waveStartSound = {};
    }
    if (gameState.walkSound.frameCount > 0)
    {
        UnloadSound(gameState.walkSound);
        gameState.walkSound = {};
    }
    if (gameState.duelSound.frameCount > 0)
    {
        UnloadSound(gameState.duelSound);
        gameState.duelSound = {};
    }
    if (gameState.virusSound.frameCount > 0)
    {
        UnloadSound(gameState.virusSound);
        gameState.virusSound = {};
    }
    if (gameState.splitSound.frameCount > 0)
    {
        UnloadSound(gameState.splitSound);
        gameState.splitSound = {};
    }
    if (gameState.towerSelectSound.frameCount > 0)
    {
        UnloadSound(gameState.towerSelectSound);
        gameState.towerSelectSound = {};
    }
    if (gameState.invalidSound.frameCount > 0)
    {
        UnloadSound(gameState.invalidSound);
        gameState.invalidSound = {};
    }

    gameState.nextSceneID = -1;
}
