#pragma once

#include "BattleResult.hpp"

class Character;

enum class CatacombEnemy { OssuaryGuard, StoneHunter };

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy);
