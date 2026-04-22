#include "Map.h"

Map::Map(int mapColumns, int mapRows, unsigned int *levelData,
         const char *textureFilePath, float tileSize, int textureColumns,
         int textureRows, Vector2 origin) :
         mMapColumns {mapColumns}, mMapRows {mapRows},
         mTextureAtlas { LoadTexture(textureFilePath) },
         mLevelData {levelData }, mTileSize {tileSize},
         mTextureColumns {textureColumns}, mTextureRows {textureRows},
         mOrigin {origin} { build(); }

Map::~Map() { UnloadTexture(mTextureAtlas); }

void Map::build()
{
    // Calculate map boundaries in world coordinates
    mLeftBoundary   = mOrigin.x - (mMapColumns * mTileSize) / 2.0f;
    mRightBoundary  = mOrigin.x + (mMapColumns * mTileSize) / 2.0f;
    mTopBoundary    = mOrigin.y - (mMapRows * mTileSize) / 2.0f;
    mBottomBoundary = mOrigin.y + (mMapRows * mTileSize) / 2.0f;

    // Precompute texture areas for each tile
    for (int row = 0; row < mTextureRows; row++)
    {
        for (int col = 0; col < mTextureColumns; col++)
        {
            Rectangle textureArea = {
                (float) col * (mTextureAtlas.width / mTextureColumns),
                (float) row * (mTextureAtlas.height / mTextureRows),
                (float) mTextureAtlas.width / mTextureColumns,
                (float) mTextureAtlas.height / mTextureRows
            };

            mTextureAreas.push_back(textureArea);
        }
    }
}

void Map::render()
{
    // Draw each tile in the map
    for (int row = 0; row < mMapRows; row++)
    {
        // Draw each column in the row
        for (int col = 0; col < mMapColumns; col++)
        {
            // Get the tile index at the current row and column
            int tile = mLevelData[row * mMapColumns + col];

            // If the tile index is -1, we do not draw anything
            if (tile == -1) continue;

            Rectangle destinationArea = {
                mLeftBoundary + col * mTileSize,
                mTopBoundary  + row * mTileSize, // y-axis is inverted
                mTileSize,
                mTileSize
            };

            // Draw the tile
            DrawTexturePro(
                mTextureAtlas,
                mTextureAreas[tile - 1], // -1 because tile indices start at 1
                destinationArea,
                {0.0f, 0.0f}, // origin
                0.0f,         // rotation
                WHITE         // color
            );
        }
    }
}

bool Map::isSolidTileAt(Vector2 position, float *xOverlap, float *yOverlap)
{
    *xOverlap = 0.0f;
    *yOverlap = 0.0f;

    if (position.x < mLeftBoundary || position.x > mRightBoundary ||
        position.y < mTopBoundary  || position.y > mBottomBoundary)
        return false;

    int tileXIndex = floor((position.x - mLeftBoundary) / mTileSize);
    int tileYIndex = floor((position.y - mTopBoundary) / mTileSize);

    if (tileXIndex < 0 || tileXIndex >= mMapColumns ||
        tileYIndex < 0 || tileYIndex >= mMapRows)
        return false;

    int tile = mLevelData[tileYIndex * mMapColumns + tileXIndex];
    if (tile == -1) return false;

    float tileCentreX = mLeftBoundary + tileXIndex * mTileSize + mTileSize / 2.0f;
    float tileCentreY = mTopBoundary + tileYIndex * mTileSize + mTileSize / 2.0f;
    
    /*
    When our collision probe touches a solid tile, we calculate how far the probe has penetrated into that tile along each axis — this is what we call the overlap. Each tile has a center point and a known half-size (half of mTileSize). By comparing the probe’s position to the tile’s center, we find how deep the probe is inside the tile: if the distance between them is smaller than the tile’s half-size, then the probe is overlapping. The overlap value (mTileSize / 2) - fabs(position - tileCenter) tells us exactly how much to push the entity back so that it sits flush against the tile’s edge without clipping inside. We calculate this separately for both the X and Y axes, which lets us resolve collisions in either direction — for example, preventing the player from sinking into the ground or walking through walls.
    */
    *xOverlap = fmaxf(0.0f, (mTileSize / 2.0f) - fabs(position.x - tileCentreX));
    *yOverlap = fmaxf(0.0f, (mTileSize / 2.0f) - fabs(position.y - tileCentreY));

    return true;
}

// returns the raw tile value at a grid position, or -1 if out of bounds
int Map::getTileAt(int col, int row) const
{
    if (col < 0 || col >= mMapColumns || row < 0 || row >= mMapRows) return -1;
    return (int)mLevelData[row * mMapColumns + col];
}

// true if the tile at this grid position is in the allowed placement list
bool Map::isPlaceable(int col, int row) const
{
    int tile = getTileAt(col, row);
    if (tile == -1) return false;
    for (int idx : mPlaceableTileIndices)
        if (idx == tile) return true;
    return false;
}

// converts a world-space position to a tile grid coordinate; returns false if outside the map
bool Map::worldToTile(Vector2 worldPos, int *outCol, int *outRow) const
{
    if (worldPos.x < mLeftBoundary || worldPos.x >= mRightBoundary ||
        worldPos.y < mTopBoundary  || worldPos.y >= mBottomBoundary)
        return false;

    *outCol = (int)floor((worldPos.x - mLeftBoundary) / mTileSize);
    *outRow = (int)floor((worldPos.y - mTopBoundary)  / mTileSize);
    return true;
}

// world-space center of a tile, used to snap placed towers to the grid
Vector2 Map::tileCenter(int col, int row) const
{
    return {
        mLeftBoundary + col * mTileSize + mTileSize / 2.0f,
        mTopBoundary  + row * mTileSize + mTileSize / 2.0f
    };
}
