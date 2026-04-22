#ifndef ENTITY_H
#define ENTITY_H

#include "Map.h"

enum Direction    { LEFT, UP, RIGHT, DOWN, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT, IDLE_DIR };
enum EntityStatus { ACTIVE, INACTIVE                   };
enum EntityType   { PLAYER, BLOCK, PLATFORM, NPC, NONE };
enum AIType       { PATHWALKER,   // walks the level path
                    VIRUS,        // free-flying movement
                    BOSS_EVASIVE, // hacker movement
                    TOWER_AI      // tower targeting logic
                  };

enum EnemyKind { NO_ENEMY, KIND_BUG, KIND_VIRUS, KIND_MALWARE, KIND_WORM, KIND_HACKER };

class Entity
{
private:
    Vector2 mPosition;
    Vector2 mMovement;
    Vector2 mVelocity;
    Vector2 mAcceleration;

    Vector2 mScale;
    Vector2 mColliderDimensions;

    Texture2D mTexture;
    TextureType mTextureType;
    Vector2 mSpriteSheetDimensions;

    std::map<Direction, std::vector<int>> mAnimationAtlas;
    std::vector<int> mAnimationIndices;
    Direction mDirection;
    int mFrameSpeed;

    int mCurrentFrameIndex = 0;
    float mAnimationTime = 0.0f;

    bool mIsJumping = false;
    float mJumpingPower = 0.0f;

    int mSpeed;
    float mAngle;

    bool mIsCollidingTop    = false;
    bool mIsCollidingBottom = false;
    bool mIsCollidingRight  = false;
    bool mIsCollidingLeft   = false;

    EntityStatus mEntityStatus = ACTIVE;
    EntityType   mEntityType;

    AIType  mAIType;

    bool isColliding(Entity *other) const;

    void checkCollisionY(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionY(Map *map);

    void checkCollisionX(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionX(Map *map);

    void resetColliderFlags()
    {
        mIsCollidingTop    = false;
        mIsCollidingBottom = false;
        mIsCollidingRight  = false;
        mIsCollidingLeft   = false;
    }

    const std::vector<int>* getActiveAnimationFrames() const;
    void animate(float deltaTime);
    void AIActivate(Entity *target);
    void AIPathWalk(); // walks waypoint to waypoint
    void AIVirus();    // spirals viruses toward the heart
    void AIBossEvasive(); // hacker boss movement
    void AITower(); // tower targeting and fire requests

    int   mHP      = 1;
    int   mMaxHP   = 1;
    bool  mHasSplit = false;  // stops repeat splitting
    int   mMalwareStage = 0;  // 0 = parent, 1 = child, 2 = grandchild

    std::vector<Vector2> mWaypoints;
    int   mCurrentWaypoint = 0;

    float mVirusPhase = 0.0f;

    Vector2 mTargetPos = {};

    bool    mFireRequested = false;

    TowerType mTowerKind    = NO_TOWER_T;
    float     mRange        = 150.0f;
    float     mFireCooldown = 1.5f;
    float     mFireTimer    = 0.0f;

    EnemyKind mEnemyKind  = NO_ENEMY;

    Color     mColor            = WHITE;
    int       mProjectileDamage = 1;

public:
    static constexpr int   DEFAULT_SIZE          = 250;
    static constexpr int   DEFAULT_SPEED         = 200;
    static constexpr int   DEFAULT_FRAME_SPEED   = 14;
    static constexpr float Y_COLLISION_THRESHOLD = 0.5f;

    Entity();
    Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
        EntityType entityType);
    Entity(Vector2 position, Vector2 scale, const char *textureFilepath,
        TextureType textureType, Vector2 spriteSheetDimensions,
        std::map<Direction, std::vector<int>> animationAtlas,
        EntityType entityType);
    ~Entity();

    void update(float deltaTime, Entity *player, Map *map,
        Entity *collidableEntities, int collisionCheckCount);
    void render();
    void normaliseMovement() { Normalise(&mMovement); }

    void jump()       { mIsJumping = true;  }
    void activate()   { mEntityStatus  = ACTIVE;   }
    void deactivate() { mEntityStatus  = INACTIVE; }
    void displayCollider();

    bool isActive() const { return mEntityStatus == ACTIVE; }

    void moveUp()    { mMovement.y = -1; mDirection = UP;    }
    void moveDown()  { mMovement.y =  1; mDirection = DOWN;  }
    void moveLeft()  { mMovement.x = -1; mDirection = LEFT;  }
    void moveRight() { mMovement.x =  1; mDirection = RIGHT; }

    void resetMovement() { mMovement = { 0.0f, 0.0f }; }

    Vector2     getPosition()              const { return mPosition;              }
    Vector2     getMovement()              const { return mMovement;              }
    Vector2     getVelocity()              const { return mVelocity;              }
    Vector2     getAcceleration()          const { return mAcceleration;          }
    Vector2     getScale()                 const { return mScale;                 }
    Vector2     getColliderDimensions()    const { return mColliderDimensions;    }
    Vector2     getSpriteSheetDimensions() const { return mSpriteSheetDimensions; }
    Texture2D   getTexture()               const { return mTexture;               }
    TextureType getTextureType()           const { return mTextureType;           }
    Direction   getDirection()             const { return mDirection;             }
    int         getFrameSpeed()            const { return mFrameSpeed;            }
    float       getJumpingPower()          const { return mJumpingPower;          }
    bool        isJumping()                const { return mIsJumping;             }
    int         getSpeed()                 const { return mSpeed;                 }
    float       getAngle()                 const { return mAngle;                 }
    EntityType  getEntityType()            const { return mEntityType;            }
    AIType      getAIType()                const { return mAIType;                }
    Color       getColor()                 const { return mColor;                 }
    int         getProjectileDamage()      const { return mProjectileDamage;      }
    Vector2     getTargetPos()             const { return mTargetPos;             }

    bool isCollidingTop()    const { return mIsCollidingTop;    }
    bool isCollidingBottom() const { return mIsCollidingBottom; }
    bool isCollidingRight()  const { return mIsCollidingRight;  } // used for bounce + despawn checks
    bool isCollidingLeft()   const { return mIsCollidingLeft;   } // used for bounce + despawn checks

    std::map<Direction, std::vector<int>> getAnimationAtlas() const { return mAnimationAtlas; }

    void setPosition(Vector2 newPosition)
        { mPosition = newPosition;                 }
    void setMovement(Vector2 newMovement)
        { mMovement = newMovement;                 }
    void setAcceleration(Vector2 newAcceleration)
        { mAcceleration = newAcceleration;         }
    void setScale(Vector2 newScale)
        { mScale = newScale;                       }
    void setTexture(const char *textureFilepath)
    {
        if (mTexture.id != 0) UnloadTexture(mTexture);
        mTexture = LoadTexture(textureFilepath);
        mCurrentFrameIndex = 0;
        mAnimationTime = 0.0f;
    }
    void setColliderDimensions(Vector2 newDimensions)
        { mColliderDimensions = newDimensions;     }
    void setSpriteSheetDimensions(Vector2 newDimensions)
        { mSpriteSheetDimensions = newDimensions;  }
    void setTextureType(TextureType type) 
    {
        mTextureType = type;
        mCurrentFrameIndex = 0;
        mAnimationTime = 0.0f;
        if (type == SINGLE)
        {
            mAnimationAtlas.clear();
            mAnimationIndices.clear();
        }
    }
    void setAnimationAtlas(std::map<Direction, std::vector<int>> atlas)
    {
        mAnimationAtlas = atlas;
        mCurrentFrameIndex = 0;
        mAnimationTime = 0.0f;
        if (mTextureType == ATLAS)
        {
            const std::vector<int> *frames = getActiveAnimationFrames();
            mAnimationIndices = (frames != nullptr) ? *frames : std::vector<int> {};
        }
    }
    void setSpeed(int newSpeed)
        { mSpeed  = newSpeed;                      }
    void setFrameSpeed(int newSpeed)
        { mFrameSpeed = newSpeed;                  }
    void setJumpingPower(float newJumpingPower)
        { mJumpingPower = newJumpingPower;         }
    void setAngle(float newAngle)
        { mAngle = newAngle;                       }
    void setEntityType(EntityType entityType)
        { mEntityType = entityType;                }
    void setDirection(Direction newDirection)
    {
        mDirection = newDirection;
        if (mTextureType == ATLAS)
        {
            const std::vector<int> *frames = getActiveAnimationFrames();
            if (frames != nullptr) mAnimationIndices = *frames;
        }
    }
    
    void setAIType(AIType newType)
        { mAIType = newType;                       }

    static void setVirusMotionTuning(float outerRadius, float outerCollapseSpeed,
                                     float innerCollapseSpeed, float angularVelocity);
    void setColor(Color color)
        { mColor = color;                          }
    void setProjectileDamage(int damage)
        { mProjectileDamage = damage;              }

    void  setHP(int hp)       { mMaxHP = hp; mHP = hp;                         }
    void  takeDamage(int dmg) { mHP -= dmg; if (mHP <= 0) deactivate();        }
    int   getHP()       const { return mHP;                                     }
    int   getMaxHP()    const { return mMaxHP;                                  }
    bool  hasSplit()    const { return mHasSplit;                               }
    void  markSplit()         { mHasSplit = true;                               }
    int   getMalwareStage() const { return mMalwareStage;                       }
    void  setMalwareStage(int stage) { mMalwareStage = stage;                   }
    void  setWaypoints(const std::vector<Vector2> &pts) { mWaypoints = pts; mCurrentWaypoint = 0; }
    bool  reachedEnd()  const { return !mWaypoints.empty() && mCurrentWaypoint >= (int)mWaypoints.size(); }
    int   getCurrentWaypoint() const { return mCurrentWaypoint; }
    void  setCurrentWaypoint(int wp) { mCurrentWaypoint = wp; }

    void  setTargetPos(Vector2 pos)     { mTargetPos = pos;    }

    void      setTowerKind(TowerType k) { mTowerKind = k;      }
    TowerType getTowerKind()      const { return mTowerKind;   }
    void      setRange(float r)         { mRange = r;          }
    float     getRange()          const { return mRange;       }
    void      setFireCooldown(float s)  { mFireCooldown = s;   }
    void      tickFireTimer(float dt)   { mFireTimer += dt;    }
    void      resetFireTimer()          { mFireTimer = 0.0f;   }
    bool      canFire()           const { return mFireTimer >= mFireCooldown; }
    float     getFireTimer()      const { return mFireTimer;   }
    float     getFireCooldown()   const { return mFireCooldown;}
    bool      consumeFireRequest()
    {
        bool requested = mFireRequested;
        mFireRequested = false;
        return requested;
    }

    void      setEnemyKind(EnemyKind k)
    {
        mEnemyKind = k;
        mHasSplit = false;
        mMalwareStage = 0;
    }
    EnemyKind getEnemyKind()      const { return mEnemyKind;  }

};

#endif // ENTITY_H
