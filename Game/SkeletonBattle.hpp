#pragma once

#include "BattleResult.hpp"

#include <random>

class Character;

BattleResult fightSkeleton(Character& hero);
BattleResult fightSkeleton(Character& hero, std::mt19937& random);
