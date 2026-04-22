#include "Entity.h"

static Entity *gTowerAIEntities = nullptr;
static int     gTowerAIEntityCount = 0;
static float   gAIDeltaTime = 0.0f;

static float gVirusOuterRadius      = 262.0f;
static float gVirusOuterCollapseSpd = 140.0f;
static float gVirusInnerCollapseSpd =  54.0f;
static float gVirusAngularVelocity  =   4.8f;

Entity::Entity() : mPosition {0.0f, 0.0f}, mMovement {0.0f, 0.0f},
                   mVelocity {0.0f, 0.0f}, mAcceleration {0.0f, 0.0f},
                   mScale {DEFAULT_SIZE, DEFAULT_SIZE},
                   mColliderDimensions {DEFAULT_SIZE, DEFAULT_SIZE},
                   mTexture {}, mTextureType {SINGLE}, mAngle {0.0f},
                   mSpriteSheetDimensions {}, mDirection {RIGHT},
                   mAnimationAtlas {{}}, mAnimationIndices {}, mFrameSpeed {0},
                   mEntityType {NONE}, mAIType {PATHWALKER},
                   mSpeed {DEFAULT_SPEED} { }

Entity::Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
    EntityType entityType) : mPosition {position}, mVelocity {0.0f, 0.0f},
    mAcceleration {0.0f, 0.0f}, mScale {scale}, mMovement {0.0f, 0.0f},
    mColliderDimensions {scale}, mTexture {LoadTexture(textureFilepath)},
    mTextureType {SINGLE}, mDirection {RIGHT}, mAnimationAtlas {{}},
    mAnimationIndices {}, mFrameSpeed {0}, mSpeed {DEFAULT_SPEED},
    mAngle {0.0f}, mEntityType {entityType},
    mAIType {PATHWALKER} { }

Entity::Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
        TextureType textureType, Vector2 spriteSheetDimensions, std::map<Direction,
        std::vector<int>> animationAtlas, EntityType entityType) :
        mPosition {position}, mVelocity {0.0f, 0.0f},
        mAcceleration {0.0f, 0.0f}, mMovement { 0.0f, 0.0f }, mScale {scale},
        mColliderDimensions {scale}, mTexture {LoadTexture(textureFilepath)},
        mTextureType {ATLAS}, mSpriteSheetDimensions {spriteSheetDimensions},
        mAnimationAtlas {animationAtlas}, mDirection {RIGHT},
        mAnimationIndices {animationAtlas.at(RIGHT)},
        mFrameSpeed {DEFAULT_FRAME_SPEED}, mAngle { 0.0f },
        mSpeed { DEFAULT_SPEED }, mEntityType {entityType},
        mAIType {PATHWALKER} { }

Entity::~Entity()
{
    if (mTexture.id != 0) UnloadTexture(mTexture);
};

const std::vector<int>* Entity::getActiveAnimationFrames() const
{
    auto directionIt = mAnimationAtlas.find(mDirection);
    if (directionIt != mAnimationAtlas.end()) return &directionIt->second;

    if (!mAnimationAtlas.empty()) return &mAnimationAtlas.begin()->second;

    return nullptr;
}

void Entity::checkCollisionY(Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        // STEP 1: For every entity that our player can collide with...
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            // STEP 2: Calculate the distance between its centre and our centre
            //         and use that to calculate the amount of overlap between
            //         both bodies.
            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap  = fabs(yDistance - (mColliderDimensions.y / 2.0f) -
                              (collidableEntity->mColliderDimensions.y / 2.0f));

            // STEP 3: "Unclip" ourselves from the other entity, and zero our
            //         vertical velocity.
            if (mVelocity.y > 0)
            {
                mPosition.y -= yOverlap;
                mVelocity.y  = 0;
                mIsCollidingBottom = true;
            } else if (mVelocity.y < 0)
            {
                mPosition.y += yOverlap;
                mVelocity.y  = 0;
                mIsCollidingTop = true;

                if (collidableEntity->mEntityType == BLOCK)
                    collidableEntity->deactivate();
            }
        }
    }
}

void Entity::checkCollisionX(Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            // When standing on a platform, we're always slightly overlapping
            // it vertically due to gravity, which causes false horizontal
            // collision detections. So the solution I found is only resolve X
            // collisions if there's significant Y overlap, preventing the
            // platform we're standing on from acting like a wall.
            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap  = fabs(yDistance - (mColliderDimensions.y / 2.0f) - (collidableEntity->mColliderDimensions.y / 2.0f));

            // Skip if barely touching vertically (standing on platform)
            if (yOverlap < Y_COLLISION_THRESHOLD) continue;

            float xDistance = fabs(mPosition.x - collidableEntity->mPosition.x);
            float xOverlap  = fabs(xDistance - (mColliderDimensions.x / 2.0f) - (collidableEntity->mColliderDimensions.x / 2.0f));

            if (mVelocity.x > 0) {
                mPosition.x     -= xOverlap;
                mVelocity.x      = 0;

                // Collision!
                mIsCollidingRight = true;
            } else if (mVelocity.x < 0) {
                mPosition.x    += xOverlap;
                mVelocity.x     = 0;

                // Collision!
                mIsCollidingLeft = true;
            }
        }
    }
}

void Entity::checkCollisionY(Map *map)
{
    if (map == nullptr) return;

    Vector2 topCentreProbe    = { mPosition.x, mPosition.y - (mColliderDimensions.y / 2.0f) };
    Vector2 topLeftProbe      = { mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f) };
    Vector2 topRightProbe     = { mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y - (mColliderDimensions.y / 2.0f) };

    Vector2 bottomCentreProbe = { mPosition.x, mPosition.y + (mColliderDimensions.y / 2.0f) };
    Vector2 bottomLeftProbe   = { mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f) };
    Vector2 bottomRightProbe  = { mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y + (mColliderDimensions.y / 2.0f) };

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // COLLISION ABOVE (jumping upward)
    if ((map->isSolidTileAt(topCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topLeftProbe, &xOverlap, &yOverlap)   ||
         map->isSolidTileAt(topRightProbe, &xOverlap, &yOverlap)) && mVelocity.y < 0.0f)
    {
        mPosition.y += yOverlap;   // push down
        mVelocity.y  = 0.0f;
        mIsCollidingTop = true;
    }

    // COLLISION BELOW (falling downward)
    if ((map->isSolidTileAt(bottomCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomLeftProbe, &xOverlap, &yOverlap)   ||
         map->isSolidTileAt(bottomRightProbe, &xOverlap, &yOverlap)) && mVelocity.y > 0.0f)
    {
        mPosition.y -= yOverlap;   // push up
        mVelocity.y  = 0.0f;
        mIsCollidingBottom = true;
    }
}

void Entity::checkCollisionX(Map *map)
{
    if (map == nullptr) return;

    Vector2 leftCentreProbe   = { mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y };

    Vector2 rightCentreProbe  = { mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y };

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // COLLISION ON RIGHT (moving right)
    if (map->isSolidTileAt(rightCentreProbe, &xOverlap, &yOverlap)
         && mVelocity.x > 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x -= xOverlap * 1.01f;   // push left
        mVelocity.x  = 0.0f;
        mIsCollidingRight = true;
    }

    // COLLISION ON LEFT (moving left)
    if (map->isSolidTileAt(leftCentreProbe, &xOverlap, &yOverlap)
         && mVelocity.x < 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x += xOverlap * 1.01;   // push right
        mVelocity.x  = 0.0f;
        mIsCollidingLeft = true;
    }
}

bool Entity::isColliding(Entity *other) const
{
    if (!other->isActive() || other == this) return false;

    float xDistance = fabs(mPosition.x - other->getPosition().x) -
        ((mColliderDimensions.x + other->getColliderDimensions().x) / 2.0f);
    float yDistance = fabs(mPosition.y - other->getPosition().y) -
        ((mColliderDimensions.y + other->getColliderDimensions().y) / 2.0f);

    if (xDistance < 0.0f && yDistance < 0.0f) return true;

    return false;
}

void Entity::animate(float deltaTime)
{
    const std::vector<int> *frames = getActiveAnimationFrames();
    if (frames == nullptr || frames->empty()) return;

    mAnimationIndices = *frames;

    mAnimationTime += deltaTime;
    float framesPerSecond = 1.0f / mFrameSpeed;

    if (mAnimationTime >= framesPerSecond)
    {
        mAnimationTime = 0.0f;

        mCurrentFrameIndex++;
        mCurrentFrameIndex %= mAnimationIndices.size();
    }
}

// pathwalker just follows the level path
void Entity::AIPathWalk()
{
    if (mWaypoints.empty() || mCurrentWaypoint >= (int)mWaypoints.size()) return;

    Vector2 target = mWaypoints[mCurrentWaypoint];
    float dx = target.x - mPosition.x;
    float dy = target.y - mPosition.y;
    float dist = sqrtf(dx * dx + dy * dy);

    if (dist < 4.0f) { mCurrentWaypoint++; return; } // close enough to move on

    Vector2 dir = { dx / dist, dy / dist };
    mPosition.x += dir.x * (float)mSpeed * gAIDeltaTime;
    mPosition.y += dir.y * (float)mSpeed * gAIDeltaTime;

    if (mEnemyKind != KIND_HACKER)
    {
        mAngle = atan2f(dir.y, dir.x) * (180.0f / PI) + 180.0f;
    }

    float ax = fabsf(dir.x);
    float ay = fabsf(dir.y);
    bool goR = dir.x > 0.0f;
    bool goD = dir.y > 0.0f;

    // point the sprite direction to whichever of the 8 directions best matches
    //the path segment the enemy is currently walking, so it faces where it's going
    if (ax > ay * 0.414f && ay > ax * 0.414f)
    {
        if (goR)
        {
            if (goD) mDirection = DOWN_RIGHT;
            else     mDirection = UP_RIGHT;
        }
        else
        {
            if (goD) mDirection = DOWN_LEFT;
            else     mDirection = UP_LEFT;
        }
    }
    else if (ax > ay)
    {
        if (goR) mDirection = RIGHT;
        else     mDirection = LEFT;
    }
    else
    {
        if (goD) mDirection = DOWN;
        else     mDirection = UP;
    }
}

void Entity::setVirusMotionTuning(float outerRadius, float outerCollapseSpeed,
                                  float innerCollapseSpeed, float angularVelocity)
{
    gVirusOuterRadius      = outerRadius;
    gVirusOuterCollapseSpd = outerCollapseSpeed;
    gVirusInnerCollapseSpd = innerCollapseSpeed;
    gVirusAngularVelocity  = angularVelocity;
}

// viruses spiral inward toward the heart.
void Entity::AIVirus()
{
    mVirusPhase += gAIDeltaTime * 3.0f; // keeps the pulse effect moving

    float fromHeartX = mPosition.x - mTargetPos.x;
    float fromHeartY = mPosition.y - mTargetPos.y;
    float radius = sqrtf(fromHeartX * fromHeartX + fromHeartY * fromHeartY);
    float angle  = atan2f(fromHeartY, fromHeartX);

    // outer zone collapses faster to pull distant viruses in; inner zone slows them near the heart
    float collapseSpeed;
    if (radius > gVirusOuterRadius)
        collapseSpeed = gVirusOuterCollapseSpd;
    else
        collapseSpeed = gVirusInnerCollapseSpd;

    radius = fmaxf(0.0f, radius - collapseSpeed * gAIDeltaTime);
    angle += gVirusAngularVelocity * gAIDeltaTime;

    mPosition.x = mTargetPos.x + cosf(angle) * radius;
    mPosition.y = mTargetPos.y + sinf(angle) * radius;
    mAngle += 720.0f * gAIDeltaTime;
    if (cosf(angle) < 0.0f)
        mDirection = LEFT;
    else
        mDirection = RIGHT;
}

// hacker strafes left and right while drifting toward the pc
void Entity::AIBossEvasive()
{
    constexpr float EDGE_PADDING         = 56.0f;
    constexpr float RUN_SPEED_MULTIPLIER = 2.5f;
    constexpr float DRIFT_FACTOR         = 0.27f;

    if (mDirection != LEFT && mDirection != RIGHT)
        if (mPosition.x <= mTargetPos.x)
            mDirection = RIGHT;
        else
            mDirection = LEFT;

    float runSign;
    if (mDirection == LEFT)
        runSign = -1.0f;
    else
        runSign = 1.0f;
    mPosition.x += runSign * (float)mSpeed * RUN_SPEED_MULTIPLIER * gAIDeltaTime;

    if (mPosition.x < EDGE_PADDING)
    {
        mPosition.x = EDGE_PADDING;
        mDirection = RIGHT;
    }
    else if (mPosition.x > SCREEN_WIDTH - EDGE_PADDING)
    {
        mPosition.x = SCREEN_WIDTH - EDGE_PADDING;
        mDirection = LEFT;
    }

    float toTargetX = mTargetPos.x - mPosition.x;
    float toTargetY = mTargetPos.y - mPosition.y;
    float distanceToTarget = sqrtf(toTargetX * toTargetX + toTargetY * toTargetY);
    if (distanceToTarget > 0.001f)
    {
        float driftScale = ((float)mSpeed * DRIFT_FACTOR * gAIDeltaTime) / distanceToTarget;
        mPosition.x += toTargetX * driftScale;
        mPosition.y += toTargetY * driftScale;
    }

    mAngle = 0.0f;
}

void Entity::AITower()
{
    mFireRequested = false;
    tickFireTimer(gAIDeltaTime);

    if (gTowerAIEntities == nullptr) return;

    Entity *target = nullptr;
    float closest = mRange;
    for (int i = 0; i < gTowerAIEntityCount; i++)
    {
        Entity *enemy = &gTowerAIEntities[i];
        if (!enemy->isActive()) continue;

        if (enemy->getEnemyKind() == KIND_VIRUS && mTowerKind != SCANNER_T) continue;
        if (mTowerKind == SCANNER_T && enemy->getEnemyKind() != KIND_VIRUS) continue;

        float distance = Vector2Distance(mPosition, enemy->getPosition());
        if (distance < closest)
        {
            closest = distance;
            target = enemy;
        }
    }

    if (target == nullptr) return;

    mTargetPos = target->getPosition();
    float directionX = mTargetPos.x - mPosition.x;
    float directionY = mTargetPos.y - mPosition.y;
    float magnitude = sqrtf(directionX * directionX + directionY * directionY);
    if (magnitude <= 0.001f) return;

    Vector2 direction = { directionX / magnitude, directionY / magnitude };
    float ax = fabsf(direction.x), ay = fabsf(direction.y);
    bool goRight = direction.x > 0.0f, goDown = direction.y > 0.0f;
    // same 8-directional sector logic as AIPathWalk — see that function for explanation
    if (ax > ay * 0.414f && ay > ax * 0.414f)
    {
        // diagonal sector
        if (goRight)
        {
            if (goDown) mDirection = DOWN_RIGHT;
            else        mDirection = UP_RIGHT;
        }
        else
        {
            if (goDown) mDirection = DOWN_LEFT;
            else        mDirection = UP_LEFT;
        }
    }
    else if (ax > ay)
    {
        // horizontal dominates
        if (goRight) mDirection = RIGHT;
        else         mDirection = LEFT;
    }
    else
    {
        // vertical dominates
        if (goDown) mDirection = DOWN;
        else        mDirection = UP;
    }

    if (canFire()) mFireRequested = true;
}

void Entity::AIActivate(Entity *target)
{
    (void)target;

    switch (mAIType)
    {
    case PATHWALKER:
        AIPathWalk();
        break;

    case VIRUS:
        AIVirus();
        break;

    case BOSS_EVASIVE:
        AIBossEvasive();
        break;

    case TOWER_AI:
        AITower();
        break;

    default:
        break;
    }
}

void Entity::update(float deltaTime, Entity *player, Map *map,
    Entity *collidableEntities, int collisionCheckCount)
{
    if (mEntityStatus == INACTIVE) return;

    gAIDeltaTime = deltaTime;
    if (mAIType == TOWER_AI)
    {
        gTowerAIEntities = collidableEntities;
        gTowerAIEntityCount = collisionCheckCount;
    }
    else
    {
        gTowerAIEntities = nullptr;
        gTowerAIEntityCount = 0;
    }

    if (mEntityType == NPC) AIActivate(player);

    bool usesCustomMovement = (mAIType == PATHWALKER  ||
                               mAIType == VIRUS      ||
                               mAIType == BOSS_EVASIVE ||
                               mAIType == TOWER_AI);
    if (usesCustomMovement)
    {
        if (mTextureType == ATLAS) animate(deltaTime);
        return;
    }

    resetColliderFlags();

    mVelocity.x = mMovement.x * mSpeed;

    mVelocity.x += mAcceleration.x * deltaTime;
    mVelocity.y += mAcceleration.y * deltaTime;

    // ––––– JUMPING ––––– //
    if (mIsJumping)
    {
        // STEP 1: Immediately return the flag to its original false state
        mIsJumping = false;

        // STEP 2: The player now acquires an upward velocity
        mVelocity.y -= mJumpingPower;
    }

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(collidableEntities, collisionCheckCount);
    checkCollisionY(map);

    mPosition.x += mVelocity.x * deltaTime;
    checkCollisionX(collidableEntities, collisionCheckCount);
    checkCollisionX(map);

    if (mTextureType == ATLAS) animate(deltaTime);
}
void Entity::render()
{
    if(mEntityStatus == INACTIVE) return;

    Rectangle textureArea;

    switch (mTextureType)
    {
        case SINGLE:
            // Whole texture (UV coordinates)
            textureArea = {
                // top-left corner
                0.0f, 0.0f,

                // bottom-right corner (of texture)
                static_cast<float>(mTexture.width),
                static_cast<float>(mTexture.height)
            };
            break;
        case ATLAS:
            textureArea = getUVRectangle(
                &mTexture,
                mAnimationIndices[mCurrentFrameIndex],
                mSpriteSheetDimensions.x,
                mSpriteSheetDimensions.y
            );

        default: break;
    }

    if (mEnemyKind == KIND_HACKER && mDirection == LEFT)
    {
        textureArea.x += textureArea.width;
        textureArea.width *= -1.0f;
    }

    if (mEnemyKind == KIND_WORM)
    {
        textureArea.x += textureArea.width;
        textureArea.width *= -1.0f;
        textureArea.y += textureArea.height;
        textureArea.height *= -1.0f;
    }

    Vector2 renderScale = mScale;
    if (mEnemyKind == KIND_VIRUS)
    {
        float pulseScale = 1.0f + 0.32f * sinf(mVirusPhase * 4.0f);
        renderScale = Vector2Scale(renderScale, pulseScale);
    }

    // Destination rectangle – centred on gPosition
    Rectangle destinationArea = {
        mPosition.x,
        mPosition.y,
        static_cast<float>(renderScale.x),
        static_cast<float>(renderScale.y)
    };

    // Origin inside the source texture (centre of the texture)
    Vector2 originOffset = {
        static_cast<float>(renderScale.x) / 2.0f,
        static_cast<float>(renderScale.y) / 2.0f
    };

    // Render the texture on screen
    DrawTexturePro(
        mTexture,
        textureArea, destinationArea, originOffset,
        mAngle, mColor
    );

    // displayCollider();
}

void Entity::displayCollider()
{
    // draw the collision box
    Rectangle colliderBox = {
        mPosition.x - mColliderDimensions.x / 2.0f,
        mPosition.y - mColliderDimensions.y / 2.0f,
        mColliderDimensions.x,
        mColliderDimensions.y
    };

    DrawRectangleLines(
        colliderBox.x,      // Top-left X
        colliderBox.y,      // Top-left Y
        colliderBox.width,  // Width
        colliderBox.height, // Height
        GREEN               // Color
    );
}
