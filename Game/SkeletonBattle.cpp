#include "SkeletonBattle.hpp"

#include "../Combat/Combat.hpp"
#include "../Console.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
constexpr int SkeletonMaxHp = 12;
constexpr int SkeletonDefense = 9;
constexpr int CounterattackBonus = 2;

struct SkeletonMove {
    const char* warning;
    int damage;
    bool heavy;
};

constexpr std::array<SkeletonMove, 3> SkeletonMoves{{
    {"Скелет поднимает клинок для быстрого удара.", 2, false},
    {"Скелет заносит клинок над головой. В этот ход он только замахивается.", 0, false},
    {"Скелет готов обрушить тяжёлый удар. Блок откроет его для контратаки.", 5, true}
}};

int roll(std::mt19937& random, int sides) {
    return std::uniform_int_distribution<int>{1, sides}(random);
}

void showHealthDrop(const std::string& label, int oldHp, int newHp, int maxHp) {
    std::vector<std::string> frames;
    for (int hp = oldHp; hp >= newHp; --hp) {
        frames.push_back(label + Character::formatHealthBar(hp, maxHp));
    }
    Console::fadeLine(frames);
}
}

BattleResult fightSkeleton(Character& hero) {
    Opponent skeleton{SkeletonMaxHp, SkeletonDefense, true};
    Combat combat(hero, skeleton);
    std::mt19937 random{std::random_device{}()};
    std::size_t moveIndex = 0;
    bool counterattackReady = false;

    std::cout << "\n=== Бой с Мёртвым воином ===\n";
    while (hero.hp() > 0 && skeleton.hp > 0) {
        combat.beginHeroTurn();
        const SkeletonMove& move = SkeletonMoves[moveIndex];

        std::cout << "\nТвоё здоровье: " << hero.healthBar()
                  << " | Скелет: "
                  << Character::formatHealthBar(skeleton.hp, SkeletonMaxHp) << '\n';
        Console::printStyled(move.warning, move.heavy ? TextStyle::Danger : TextStyle::Default);
        std::cout << '\n';
        if (counterattackReady) {
            std::cout << "Скелет открыт для контратаки в этот ход.\n";
        }

        const int choice = Console::choose({counterattackReady ? "Контратаковать" : "Атаковать",
                                            "Защищаться"});
        if (choice == 0) {
            return BattleResult::Interrupted;
        }

        const bool guarding = choice == 2;
        if (guarding) {
            combat.defend();
        } else {
            const int firstRoll = roll(random, 20);
            const int secondRoll = roll(random, 20);
            const int attackRoll = counterattackReady ? std::max(firstRoll, secondRoll) : firstRoll;
            const int damageDie = hero.weapon().isWeapon ? 6 : 4;
            const int damage = 1 + roll(random, damageDie) +
                               (counterattackReady ? CounterattackBonus : 0);
            const int dealt = combat.attack(attackRoll, secondRoll, damage);
            if (dealt > 0) {
                std::cout << "Ты наносишь урон: " << dealt << ".\n";
                showHealthDrop("Скелет: ", skeleton.hp + dealt, skeleton.hp, SkeletonMaxHp);
            } else {
                std::cout << "Промах.\n";
            }
            if (skeleton.hp == 0) {
                return BattleResult::Victory;
            }
        }

        if (move.damage > 0) {
            const int received = combat.receiveAttack(move.damage);
            const std::string impact = guarding ? "Ты блокируешь удар. Урон: "
                                                : "Скелет наносит урон: ";
            Console::shakeLine(impact + std::to_string(received) + '.', TextStyle::Danger);
            if (received > 0) {
                showHealthDrop("Твоё здоровье: ", hero.hp() + received, hero.hp(), hero.maxHp());
            }
        }
        counterattackReady = guarding && move.heavy;
        moveIndex = (moveIndex + 1) % SkeletonMoves.size();
    }
    return BattleResult::Defeat;
}
