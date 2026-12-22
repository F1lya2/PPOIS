#pragma once

#include "BattleResult.hpp"

#include <random>

class Character;

enum class CatacombEnemy { OssuaryGuard, StoneHunter, Abomination };

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy);
BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy, std::mt19937& random);
