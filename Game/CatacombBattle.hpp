#pragma once

#include "BattleResult.hpp"

class Character;

enum class CatacombEnemy { OssuaryGuard, StoneHunter, Abomination };

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy);
