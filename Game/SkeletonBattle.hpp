#pragma once

class Character;

enum class BattleResult { Victory, Defeat, Interrupted };

BattleResult fightSkeleton(Character& hero);
