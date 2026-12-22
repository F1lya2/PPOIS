#include "Game.hpp"

#include "CatacombBattle.hpp"
#include "HeroPortrait.hpp"
#include "SceneArt.hpp"
#include "../Console.hpp"
#include "../Story/Story.hpp"

#include <chrono>
#include <iostream>

std::vector<Game::CatacombChoice> Game::catacombChoices() const {
    using Action = CatacombAction;
    switch (state_.stage) {
        case ChapterStage::PaupersCatacombs:
            return {{"Подойти к памятнику матери", Action::ToMonument},
                    {"Пойти в восьмиугольный оссуарий", Action::ToOssuary},
                    {"Идти в дальний туннель", Action::ToTunnel}};
        case ChapterStage::MotherMonument: {
            std::vector<CatacombChoice> options{{"Вернуться на перекрёсток", Action::ToHub}};
            if (!state_.catacombs.skullPlaced && state_.hero.hasItem(ItemId::StoneSkullHalf)) {
                options.emplace_back("Установить половину черепа", Action::PlaceSkull);
            }
            if (state_.catacombs.skullPlaced) {
                options.emplace_back("Войти в потайной ход", Action::ToTreasure);
            }
            if (!state_.catacombs.blessed && state_.hero.hp() < state_.hero.maxHp()) {
                options.emplace_back("Помолиться и восстановить здоровье", Action::Pray);
            }
            return options;
        }
        case ChapterStage::OctagonalOssuary: {
            std::vector<CatacombChoice> options{{"Вернуться на перекрёсток", Action::ToHub}};
            if (!state_.catacombs.skullPlaced && !state_.hero.hasItem(ItemId::StoneSkullHalf)) {
                options.emplace_back("Забрать каменную половину черепа", Action::TakeSkull);
            }
            return options;
        }
        case ChapterStage::BonebreakerHall: {
            std::vector<CatacombChoice> options{{"Вернуться к памятнику", Action::ToMonument}};
            if (!state_.catacombs.bonebreakerTaken) {
                options.emplace_back("Подойти к саркофагу с Костеломом", Action::TakeBonebreaker);
            }
            return options;
        }
        case ChapterStage::FarTunnel:
            return {{"Вернуться на перекрёсток", Action::ToHub},
                    state_.catacombs.bossDefeated
                        ? CatacombChoice{"Выйти к свету", Action::ToExit}
                        : CatacombChoice{"Подойти к груде костей", Action::ChallengeBoss}};
        default:
            return {};
    }
}

bool Game::performCatacombAction(CatacombAction action) {
    using namespace std::chrono_literals;

    switch (action) {
        case CatacombAction::ToHub: state_.stage = ChapterStage::PaupersCatacombs; break;
        case CatacombAction::ToMonument: state_.stage = ChapterStage::MotherMonument; break;
        case CatacombAction::ToOssuary: state_.stage = ChapterStage::OctagonalOssuary; break;
        case CatacombAction::ToTunnel: state_.stage = ChapterStage::FarTunnel; break;
        case CatacombAction::ToExit: state_.stage = ChapterStage::CatacombsExit; break;
        case CatacombAction::ChallengeBoss: {
            const Scene& pile = Story::bonePile();
            const Scene& boss = Story::embodimentOfDecay();
            std::cout << '\n';
            Console::typeDescription(pile.description);
            Console::pauseFor(400ms);
            Console::shakeLine("Кости срастаются перед тобой.", TextStyle::Danger);
            Console::printHeading(boss.title, TextStyle::Danger);
            std::cout << HeroPortraitView{SceneArt::DecayIncarnate} << '\n';
            Console::typeDescription(boss.description);
            if (Console::choose({"Вступить в бой", "Отойти"}) != 1) {
                return true;
            }
            if (!winCatacombBattle(CatacombEnemy::Abomination)) {
                return false;
            }
            state_.catacombs.bossDefeated = true;
            std::cout << "Свет в дальнем конце туннеля больше никто не преграждает.\n";
            return true;
        }
        case CatacombAction::ToTreasure: state_.stage = ChapterStage::BonebreakerHall; break;
        case CatacombAction::TakeSkull: {
            if (!state_.catacombs.ossuaryCleared) {
                const int approach = Console::choose({
                    "Прокрасться вдоль стены (ловкость 2+)",
                    "Вступить в бой со стражем", "Отойти"
                });
                if (approach == 0 || approach == 3) {
                    return true;
                }
                if (approach == 1 && check(state_.hero.stat(Stat::Dexterity), 2)) {
                    std::cout << "Ты минуешь кости, не потревожив стража.\n";
                } else {
                    if (approach == 1) {
                        std::cout << "Под ногой хрустит кость. Страж оживает.\n";
                    }
                    if (!winCatacombBattle(CatacombEnemy::OssuaryGuard)) {
                        return false;
                    }
                }
            }
            if (state_.hero.addItem(ItemId::StoneSkullHalf)) {
                state_.catacombs.ossuaryCleared = true;
                std::cout << "Ты забираешь каменную половину черепа.\n";
            }
            return true;
        }
        case CatacombAction::PlaceSkull:
            if (state_.hero.discard(ItemId::StoneSkullHalf)) {
                state_.catacombs.skullPlaced = true;
                Console::typeLine("Каменная половина встаёт на место.", TextStyle::Knight, 18ms);
                Console::pauseFor(250ms);
                Console::shakeLine("Открывается потайной ход.", TextStyle::Cold);
            }
            return true;
        case CatacombAction::TakeBonebreaker:
            if (!state_.catacombs.hunterDefeated) {
                const Scene& hunters = Story::stoneHunters();
                Console::printHeading(hunters.title, TextStyle::Danger);
                std::cout << HeroPortraitView{SceneArt::StoneHunters} << '\n';
                Console::typeDescription(hunters.description);
                if (Console::choose({"Рискнуть и взять клинок", "Отойти от саркофага"}) != 1) {
                    return true;
                }
                Console::shakeLine("Одна из статуй поворачивает голову.", TextStyle::Danger);
                if (!winCatacombBattle(CatacombEnemy::StoneHunter)) {
                    return false;
                }
                state_.catacombs.hunterDefeated = true;
            }
            if (state_.hero.addItem(ItemId::Bonebreaker)) {
                state_.catacombs.bonebreakerTaken = true;
                std::cout << "Ты забираешь Костелом. Клинок можно экипировать в инвентаре.\n";
            }
            return true;
        case CatacombAction::Pray:
            state_.hero.recover();
            state_.catacombs.blessed = true;
            std::cout << "У памятника ты переводишь дух. Здоровье восстановлено.\n";
            return true;
    }
    showScene();
    return true;
}

bool Game::winCatacombBattle(CatacombEnemy enemy) {
    Character hero = state_.hero;
    const BattleResult result = fightCatacombEnemy(hero, enemy);
    if (result == BattleResult::Defeat) {
        using namespace std::chrono_literals;
        std::cout << '\n';
        Console::typeLine("ПОРАЖЕНИЕ", TextStyle::Danger, 140ms);
        std::cout << "Катакомбы не отпустили тебя.\n";
    }
    if (result != BattleResult::Victory) {
        return false;
    }
    std::cout << '\n';
    Console::blinkLine("ПОБЕДА", TextStyle::Victory);
    state_.hero = std::move(hero);
    return true;
}
