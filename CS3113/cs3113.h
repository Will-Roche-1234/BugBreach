#ifndef CS3113_H
#define CS3113_H
#define LOG(argument) std::cout << argument << '\n'

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <map>
#include <vector>
#include <string>
#include <iostream>

enum AppStatus   { TERMINATED, RUNNING };
enum TextureType { SINGLE, ATLAS       };

constexpr int SCREEN_WIDTH  = 1000,
              SCREEN_HEIGHT = 600;

constexpr int SCENE_MENU   = 0,
              SCENE_LEVELA = 1,
              SCENE_LEVELB = 2,
              SCENE_LEVELC = 3,
              SCENE_LOSE   = 4,
              SCENE_WIN    = 5;

constexpr int MAX_TOWERS      = 100,
              MAX_PROJECTILES = 150,
              MAX_ENEMIES     = 100;

constexpr int PC_MAX_HP             = 10,
              STARTING_CURRENCY     = 150,
              TOWER_COST_FIREWALL   = 50,
              TOWER_COST_ENCRYPTION = 75,
              TOWER_COST_SCANNER    = 50,
              CURRENCY_PER_KILL     = 10,
              CURRENCY_WAVE_BONUS   = 25;

enum TowerType { NO_TOWER_T, FIREWALL_T, ENCRYPTION_T, SCANNER_T };

Color ColorFromHex(const char *hex);
void Normalise(Vector2 *vector);
Rectangle getUVRectangle(const Texture2D *texture, int index, int rows, int cols);
void panCamera(Camera2D *camera, const Vector2 *targetPosition);
bool isColliding(const Vector2 *positionA, const Vector2 *colliderA,
                 const Vector2 *positionB, const Vector2 *colliderB);

#endif // CS3113_H
