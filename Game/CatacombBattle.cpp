#include "CatacombBattle.hpp"

#include "BattleFeedback.hpp"

#include "../Combat/Combat.hpp"
#include "../Console.hpp"

#include <algorithm>
#include <iostream>
#include <random>
#include <vector>

namespace {
enum class MoveKind { Strike, Crush, Windup, Miasma, Lunge };

struct EnemyMove {
    const char* warning;
    int damage;
    MoveKind kind;
};

struct Encounter {
    const char* name;
    int hp;
    int defense;
    std::vector<EnemyMove> moves;
};

const Encounter OssuaryGuard{
    "Страж оссуария", 9, 8, {{
        {"Кости складываются в руку для быстрого удара.", 1, MoveKind::Strike},
        {"Страж тянется к осыпавшимся костям. Есть время на удар.", 0, MoveKind::Windup},
        {"Страж замахивается костяной лапой. Блок откроет его для контратаки.", 4, MoveKind::Crush}
    }}
};

const Encounter StoneHunter{
    "Каменный охотник", 12, 9, {{
        {"Статуя делает шаг и заносит каменную руку для удара.", 2, MoveKind::Strike},
        {"Каменный охотник переносит вес вперёд. Сейчас он не атакует.", 0, MoveKind::Windup},
        {"Статуя пытается сомкнуть каменные руки. Блок остановит захват и даст окно для контратаки.", 5, MoveKind::Crush}
    }}
};

const Encounter Abomination{
    "Воплощение разложения", 18, 9, {{
        {"Из грудной клетки вырывается зловоние. Задержи дыхание или смени позицию.", 3, MoveKind::Miasma},
        {"Кости срастаются в новый сустав. В этот ход противник не атакует.", 0, MoveKind::Windup},
        {"Существо готовит прямой выпад. Смени позицию, чтобы открыть его для удара.", 6, MoveKind::Lunge},
        {"Костяные отростки описывают широкую дугу. Блок смягчит удар.", 3, MoveKind::Crush}
    }}
};

const Encounter& encounterFor(CatacombEnemy enemy) {
    switch (enemy) {
        case CatacombEnemy::OssuaryGuard: return OssuaryGuard;
        case CatacombEnemy::StoneHunter: return StoneHunter;
        case CatacombEnemy::Abomination: return Abomination;
    }
    return OssuaryGuard;
}

int roll(std::mt19937& random, int sides) {
    return std::uniform_int_distribution<int>{1, sides}(random);
}
}

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy) {
    std::mt19937 random{std::random_device{}()};
    return fightCatacombEnemy(hero, enemy, random);
}

BattleResult fightCatacombEnemy(Character& hero, CatacombEnemy enemy, std::mt19937& random) {
    const bool boss = enemy == CatacombEnemy::Abomination;
    const Encounter& encounter = encounterFor(enemy);
    Opponent target{encounter.hp, encounter.defense, true};
    Combat combat(hero, target);
    bool opening = false;
    bool fractured = false;
    std::size_t moveIndex = 0;

    Console::printHeading(encounter.name, TextStyle::Danger, "===");
    while (hero.hp() > 0) {
        combat.beginHeroTurn();
        const auto& move = encounter.moves[moveIndex];
        std::cout << "\nГерой " << hero.healthBar() << " | " << encounter.name << ' '
                  << Character::formatHealthBar(target.hp, encounter.hp) << '\n';
        const bool dangerousMove = move.kind == MoveKind::Crush || move.kind == MoveKind::Lunge ||
                                   move.kind == MoveKind::Miasma;
        Console::printStyled(move.warning, dangerousMove ? TextStyle::Danger : TextStyle::Cold);
        std::cout << '\n';

        std::vector<std::string> options{opening ? "Контратаковать" : "Атаковать", "Защищаться"};
        const bool canWhistle = boss && hero.weapon().id == ItemId::WhistlingDeath && !hero.whistleUsed();
        if (boss) {
            options.emplace_back("Задержать дыхание");
            options.emplace_back("Сменить позицию");
            if (canWhistle) {
                options.emplace_back("Свистнуть и атаковать");
            }
        }

        const int choice = Console::choose(options);
        if (choice == 0) {
            return BattleResult::Interrupted;
        }

        const bool guarding = choice == 2;
        const bool holdBreath = choice == 3;
        const bool reposition = choice == 4;
        const bool whistle = canWhistle && choice == 5;
        if (guarding && move.kind != MoveKind::Miasma) {
            combat.defend();
        }
        if (choice == 1 || whistle) {
            if (whistle && combat.frighteningWhistle(5)) {
                std::cout << "Свист сбивает Воплощение с толку.\n";
            }
            const int first = roll(random, 20);
            const int second = roll(random, 20);
            const int damage = 1 + roll(random, hero.weapon().isWeapon ? 6 : 4) + (opening ? 2 : 0);
            const int dealt = combat.attack(opening ? std::max(first, second) : first, second, damage);
            if (dealt > 0) {
                std::cout << "Ты наносишь урон: " << dealt << ".\n";
                showBattleHealthDrop(std::string(encounter.name) + ": ", target.hp + dealt, target.hp, encounter.hp);
            } else {
                std::cout << "Промах.\n";
            }
            if (target.hp == 0) {
                return BattleResult::Victory;
            }
        }

        if (boss && !fractured && target.hp <= encounter.hp / 2) {
            fractured = true;
            --target.defense;
            Console::blinkLine("Костяная броня трескается.", TextStyle::Danger);
            std::cout << "Воплощение становится уязвимее, но бьёт сильнее.\n";
        }

        const bool avoidedMist = move.kind == MoveKind::Miasma && (holdBreath || reposition);
        const bool avoidedLunge = move.kind == MoveKind::Lunge && reposition;
        if (avoidedMist) {
            std::cout << "Тлетворное облако рассеивается. Здоровье не потеряно.\n";
        } else if (avoidedLunge) {
            std::cout << "Ты уходишь с линии выпада. Воплощение открыто для контратаки.\n";
        } else if (move.damage > 0) {
            const int pressure = fractured && move.kind != MoveKind::Miasma ? 1 : 0;
            const int received = combat.receiveAttack(move.damage + pressure);
            const std::string impact = "Получено урона: " + std::to_string(received) + '.';
            if (received >= 3 && dangerousMove) {
                Console::shakeLine(impact, TextStyle::Danger);
            } else {
                std::cout << impact << '\n';
            }
            if (received > 0) {
                showBattleHealthDrop("Твоё здоровье: ", hero.hp() + received, hero.hp(), hero.maxHp());
            }
        }
        opening = (move.kind == MoveKind::Miasma && holdBreath) ||
                  avoidedLunge || (guarding && move.kind == MoveKind::Crush);
        moveIndex = (moveIndex + 1) % encounter.moves.size();
    }
    return BattleResult::Defeat;
}
