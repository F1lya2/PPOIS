#include "BattleFeedback.hpp"

#include "../Character/Character.hpp"
#include "../Console.hpp"

#include <vector>

void showBattleHealthDrop(const std::string& label, int oldHp, int newHp, int maxHp) {
    std::vector<std::string> frames;
    for (int hp = oldHp; hp >= newHp; --hp) {
        frames.push_back(label + Character::formatHealthBar(hp, maxHp));
    }
    Console::fadeLine(frames);
}
