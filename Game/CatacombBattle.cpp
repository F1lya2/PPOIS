#include "CatacombBattle.hpp"

#include "../Combat/Combat.hpp"
#include "../Console.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <random>

namespace {
enum class MoveKind { Strike, Crush, Windup };

struct EnemyMove {
    const char* warning;
    int damage;
    MoveKind kind;
};

struct Encounter {
    const char* name;
    int hp;
    int defense;
    std::array<EnemyMove, 3> moves;
};

constexpr Encounter OssuaryGuard{
    "Страж оссуария", 9, 8, {{
        {"Кости складываются в руку для быстрого удара.", 1, MoveKind::Strike},
        {"Страж тянется к осыпавшимся костям. Есть время на удар.", 0, MoveKind::Windup},
        {"Страж замахивается костяной лапой. Блок откроет его для контратаки.", 4, MoveKind::Crush}
    }}
};

constexpr Encounter StoneHunter{
    "Каменный охотник", 12, 9, {{
        {"Статуя делает шаг и заносит каменную руку для удара.", 2, MoveKind::Strike},
        {"Каменный охотник переносит вес вперёд. Сейчас он не атакует.", 0, MoveKind::Windup},
        {"Статуя пытается сомкнуть каменные руки. Блок остановит захват и даст окно для контратаки.", 5, MoveKind::Crush}
    }}
};

int roll(std::mt19937& random, int sides) {
    return std::uniform_int_distribution<int>{1, sides}(random);
}
}

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy) {
    const Encounter& encounter = enemy == CatacombEnemy::OssuaryGuard ? OssuaryGuard : StoneHunter;
    Opponent target{encounter.hp, encounter.defense, true};
    Combat combat(hero, target);
    std::mt19937 random{std::random_device{}()};
    bool opening = false;
    std::size_t moveIndex = 0;

    std::cout << "\n=== " << encounter.name << " ===\n";
    while (hero.hp() > 0) {
        combat.beginHeroTurn();
        const auto& move = encounter.moves[moveIndex];
        std::cout << "\nГерой " << hero.healthBar() << " | " << encounter.name << ' '
                  << Character::formatHealthBar(target.hp, encounter.hp) << '\n'
                  << move.warning << '\n';

        const int choice = Console::choose({opening ? "Контратаковать" : "Атаковать", "Защищаться"});
        if (choice == 0) {
            return BattleResult::Interrupted;
        }

        const bool guarding = choice == 2;
        if (guarding) {
            combat.defend();
        } else {
            const int first = roll(random, 20);
            const int second = roll(random, 20);
            const int damage = 1 + roll(random, hero.weapon().isWeapon ? 6 : 4) + (opening ? 2 : 0);
            const int dealt = combat.attack(opening ? std::max(first, second) : first, second, damage);
            if (dealt > 0) {
                std::cout << "Ты наносишь урон: " << dealt << ".\n";
            } else {
                std::cout << "Промах.\n";
            }
            if (target.hp == 0) {
                return BattleResult::Victory;
            }
        }

        if (move.damage > 0) {
            const int received = combat.receiveAttack(move.damage);
            std::cout << "Получено урона: " << received << ".\n";
        }
        opening = guarding && move.kind == MoveKind::Crush;
        moveIndex = (moveIndex + 1) % encounter.moves.size();
    }
    return BattleResult::Defeat;
}
