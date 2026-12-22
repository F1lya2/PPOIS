#include "../Game/Game.hpp"
#include "../Console.hpp"
#include "../Dialogue/Dialogue.hpp"
#include "../Story/Story.hpp"
#include "HeroPortrait.hpp"
#include "SceneArt.hpp"
#include "SkeletonBattle.hpp"

//#include <iomanip>
#include <string>
#include <utility>
#include <string_view>
#include <vector>

namespace {
void printScene(const Scene& scene, TextStyle style, std::string_view illustration = {}) {
    Console::printHeading(scene.title, style);
    std::cout << illustration;
    Console::typeDescription(scene.description);
}

void printAnimatedScene(const Scene& scene, TextStyle style, const HeroPortraitView& illustration) {
    Console::printHeading(scene.title, style);
    std::cout << illustration << '\n';
    Console::typeDescription(scene.description);
}

void printItem(const Item& entry) {
    std::cout << '\n' << entry.name << '\n' << entry.description << '\n';
}

void printModifiers(const Character& hero) {
    for (int i = 0; i < static_cast<int>(Stat::Count); ++i) {
        const auto stat = static_cast<Stat>(i);
        const int modifier = hero.stat(stat);
        std::cout << statName(stat) << ' ';
        if (modifier > 0) {
            std::cout << std::showpos << modifier << std::noshowpos;
        } else {
            std::cout << modifier;
        }
        std::cout << '\n';
    }
}

void printWeapon(const Character& hero) {
    const Item& weapon = hero.weapon();
    std::cout << "Оружие: " << weapon.name << '\n';
    if (weapon.attackBonus != 0 || weapon.damageBonus != 0) {
        std::cout << std::showpos << "Бонус к атаке " << weapon.attackBonus
                  << " | Бонус к урону " << weapon.damageBonus << std::noshowpos << '\n';
    }
}
}

void Game::run() {
    while (std::cin) {
        Console::printHeading("VERMIS", TextStyle::Cold, "===");
        switch (Console::choose({"Новая игра", "Загрузить игру", "Выход"})) {
            case 1:
                if (selectHero()) {
                    playChapter();
                }
                break;
            case 2:
                if (save_.read(state_)) {
                    std::cout << "Сохранение загружено.\n";
                    playChapter();
                } else {
                    std::cout << "Сохранение отсутствует или повреждено.\n";
                }
                break;
            default:
                return;
        }
    }
}

bool Game::selectHero() {
    const int heroCount = static_cast<int>(HeroId::Count);
    std::vector<std::string> options;
    for (int i = 0; i < heroCount; ++i) {
        options.emplace_back(profile(static_cast<HeroId>(i)).name);
    }
    options.emplace_back("Назад");

    while (std::cin) {
        const int choice = Console::choose(options);
        if (choice == 0 || choice > heroCount) {
            return false;
        }

        const auto id = static_cast<HeroId>(choice - 1);
        const HeroProfile& entry = profile(id);
        const Character hero(id);
        std::cout << '\n' << entry.name << '\n';
        Console::typeDescription(entry.description);
        std::cout << "\nПредыстория:\n";
        Console::typeDescription(entry.background);
        std::cout << '\n';
        printModifiers(hero);
        printItem(item(entry.startingItem));
        std::cout << '\n' << heroPortrait(id);

        if (Console::choose({"Начать путешествие", "Вернуться к выбору"}) == 1) {
            state_ = {hero, ChapterStage::Outskirts};
            return true;
        }
    }
    return false;
}

void Game::playChapter() {
    showScene();
    while (std::cin) {
        std::cout << '\n';
        const ChapterStage stage = state_.stage;
        const bool resolvedCoffin = stage == ChapterStage::BladeLeft ||
                                    stage == ChapterStage::BladeTaken;
        std::vector<std::string> options{
            stage == ChapterStage::Outskirts ? "Отправиться на кладбище" :
            resolvedCoffin ? "Подняться к величественному могильнику" :
            stage == ChapterStage::GrandTomb ? "Пойти ко входу в усыпальницу" :
            stage == ChapterStage::CryptEntrance ? "Посмотреть итог главы" :
            stage >= ChapterStage::PaupersCatacombs ? "Осмотреться" : "Подойти к гробу",
            "Персонаж и состояния", "Инвентарь", "Сохранить игру", "Главное меню"
        };
        if (stage == ChapterStage::GrandTomb) {
            options.emplace_back("Подойти к рыцарю");
        } else if (stage == ChapterStage::CryptEntrance) {
            options.emplace_back("Спуститься в Катакомбы бедняков");
        }

        const auto catacombActions = catacombChoices();
        for (const auto& choice : catacombActions) {
            options.emplace_back(choice.first);
        }
        const int choice = Console::choose(options);
        if (!catacombActions.empty() && choice >= 6) {
            if (!performCatacombAction(catacombActions.at(static_cast<std::size_t>(choice - 6)).second)) {
                return;
            }
            continue;
        }

        switch (choice) {
            case 1:
                if (stage == ChapterStage::Outskirts) {
                    state_.stage = ChapterStage::Cemetery;
                    showScene();
                } else if (resolvedCoffin) {
                    state_.stage = ChapterStage::GrandTomb;
                    showScene();
                } else if (stage == ChapterStage::GrandTomb) {
                    state_.stage = ChapterStage::CryptEntrance;
                    showScene();
                } else if (stage == ChapterStage::CryptEntrance) {
                    showChapterSummary();
                } else if (stage >= ChapterStage::PaupersCatacombs) {
                    showScene();
                } else if (!chooseAtCemetery()) {
                    return;
                }
                break;
            case 2:
                showHero();
                break;
            case 3:
                openInventory();
                break;
            case 4:
                std::cout << (save_.write(state_) ? "Игра сохранена.\n"
                                                   : "Ошибка записи сохранения.\n");
                break;
            case 6:
                if (stage == ChapterStage::GrandTomb) {
                    talkToKnight();
                } else if (stage == ChapterStage::CryptEntrance) {
                    state_.stage = ChapterStage::PaupersCatacombs;
                    showScene();
                }
                break;
            default:
                return;
        }
    }
}

void Game::showScene() const {
    switch (state_.stage) {
        case ChapterStage::Outskirts:
            printScene(Story::outskirts(), TextStyle::Forest);
            printScene(Story::grotto(), TextStyle::Cold);
            break;
        case ChapterStage::Cemetery:
            printScene(Story::cemetery(), TextStyle::Cold, SceneArt::Cemetery);
            std::cout << '\n' << SceneArt::Skeleton;
            break;
        case ChapterStage::BladeLeft:
            std::cout << "Свистящая смерть осталась в гробу.\n";
            break;
        case ChapterStage::BladeTaken:
            std::cout << "Мёртвый воин побеждён. Свистящая смерть была взята.\n";
            break;
        case ChapterStage::GrandTomb:
            printScene(Story::grandTomb(), TextStyle::Cold);
            break;
        case ChapterStage::CryptEntrance:
            printAnimatedScene(Story::cryptEntrance(), TextStyle::Cold, HeroPortraitView{SceneArt::CryptEntrance});
            std::cout << "\nКонец первой главы.\n";
            break;
        case ChapterStage::PaupersCatacombs:
            printAnimatedScene(Story::paupersCatacombs(), TextStyle::Cold, HeroPortraitView{SceneArt::PaupersCatacombs});
            break;
        case ChapterStage::MotherMonument: {
            printAnimatedScene(Story::motherMonument(), TextStyle::Knight, HeroPortraitView{SceneArt::MotherMonument});
            const auto& text = Story::motherMonumentText();
            std::cout << '\n';
            Console::typeDescription(text.inscription, TextStyle::Knight);
            std::cout << '\n';
            Console::typeDescription(text.instruction, TextStyle::Cold);
            std::cout << '\n';
            Console::typeDescription(text.prayer);
            break;
        }
        case ChapterStage::OctagonalOssuary:
            printScene(Story::octagonalOssuary(), TextStyle::Cold);
            break;
        case ChapterStage::BonebreakerHall:
            printAnimatedScene(Story::bonebreakerHall(), TextStyle::Cold, HeroPortraitView{SceneArt::Bonebreaker});
            break;
        case ChapterStage::FarTunnel:
            printAnimatedScene(Story::farTunnel(), TextStyle::Cold, HeroPortraitView{SceneArt::EndOfThePath});
            break;
        case ChapterStage::CatacombsExit:
            printScene(Story::catacombsExit(), TextStyle::Cold);
            break;
    }
}

void Game::showChapterSummary() const {
    const Character& hero = state_.hero;
    Console::printHeading("Итог первой главы", TextStyle::Cold);
    std::cout << "Герой дошёл до входа в усыпальницу.\n"
              << (hero.states().has(Effect::Curse)
                      ? "Мёртвый воин побеждён. Свистящая смерть была взята.\n"
                      : "Свистящая смерть осталась в гробу.\n");
    if (state_.knightSearched) {
        std::cout << (hero.hasItem(ItemId::SeveredFinger)
                          ? "Отрубленный палец рыцаря в инвентаре.\n"
                          : "Рыцарь был обыскан. Герой выбросил отрубленный палец.\n");
    }
}

bool Game::chooseAtCemetery() {
    using namespace std::chrono_literals;

    std::cout << '\n' << HeroPortraitView{SceneArt::WhistlingDeath};
    const int choice = Dialogue::run({
        {"Взять Свистящую смерть?", {
            {"Взять оружие", -1},
            {"Оставить оружие", -2},
        }, TextStyle::Cold}
    }, state_.hero);

    if (choice == 1) {
        Character hero = state_.hero;
        Story::touchBlade(hero);
        std::cout << "Состояние получено: ";
        Console::printStyled(States::name(Effect::Curse), TextStyle::Curse);
        std::cout << ".\n";
        Console::pauseFor(2s);
        Console::typeLine("Из гроба донёсся свист...");
        Console::blinkLine("Мёртвый воин открыл глаза.");
        const BattleResult result = fightSkeleton(hero);
        if (result == BattleResult::Interrupted) {
            return false;
        }
        if (result == BattleResult::Defeat) {
            std::cout << '\n';
            Console::typeLine("ПОРАЖЕНИЕ", TextStyle::Danger, 140ms);
            std::cout << "Мёртвый воин остался у гроба.\n";
            return false;
        }

        std::cout << '\n';
        Console::blinkLine("ПОБЕДА", TextStyle::Victory);
        hero.addItem(ItemId::WhistlingDeath);
        hero.equip(ItemId::WhistlingDeath);
        state_ = {std::move(hero), ChapterStage::BladeTaken};
        printItem(state_.hero.weapon());
        printWeapon(state_.hero);
        showScene();
    } else if (choice == 2) {
        state_.stage = ChapterStage::BladeLeft;
        showScene();
    }
    return true;
}

void Game::talkToKnight() {
    using namespace std::chrono_literals;

    printScene(Story::lonelyKnight(), TextStyle::Cold);
    std::cout << '\n' << HeroPortraitView{SceneArt::LonelyKnight};
    const auto& lines = Story::knightLines();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::cout << '\n';
        Console::typeLine(lines[i], TextStyle::Knight, 18ms);
        if (i + 1 == lines.size()) {
            if (state_.knightSearched) {
                std::cout << "Ты уже обыскал рыцаря.\n";
                Console::choose({"Закончить диалог"});
            } else if (Console::choose({"Закончить диалог", "Обыскать"}) == 2) {
                state_.hero.addItem(ItemId::SeveredFinger);
                state_.knightSearched = true;
                std::cout << "В инвентарь добавлен предмет.\n";
                printItem(item(ItemId::SeveredFinger));
            }
            return;
        }
        if (Console::choose({"...", "Закончить диалог"}) != 1) {
            return;
        }
    }
}

void Game::openInventory() {
    Character& hero = state_.hero;
    std::vector<std::string> options;
    for (ItemId id : hero.inventory()) {
        const Item& entry = item(id);
        options.emplace_back(entry.name);
        if (hero.weapon().id == id) {
            options.back() += " (в руках)";
        }
    }
    if (options.empty()) {
        std::cout << "Инвентарь пуст.\n";
        return;
    }
    options.push_back("Назад");

    const int choice = Console::choose(options);
    if (choice == 0 || static_cast<std::size_t>(choice) > hero.inventory().size()) {
        return;
    }

    const ItemId id = hero.inventory()[choice - 1];
    const Item& entry = item(id);
    printItem(entry);
    if (entry.isWeapon && hero.weapon().id != id) {
        switch (Console::choose({"Взять в руки", "Выбросить", "Назад"})) {
            case 1: hero.equip(id); break;
            case 2: hero.discard(id); break;
            default: break;
        }
    } else if (Console::choose({"Выбросить", "Назад"}) == 1) {
        hero.discard(id);
    }
}

void Game::showHero() const {
    const Character& hero = state_.hero;
    std::cout << '\n' << profile(hero.id()).name << '\n';
    printModifiers(hero);
    std::cout << "Здоровье: " << hero.healthBar() << '\n';
    printWeapon(hero);
    std::cout << "Состояния:";
    bool any = false;
    for (int i = 0; i < static_cast<int>(Effect::Count); ++i) {
        const auto effect = static_cast<Effect>(i);
        if (hero.states().has(effect)) {
            std::cout << (any ? ", " : " ");
            const auto style = effect == Effect::Curse ? TextStyle::Curse : TextStyle::Default;
            Console::printStyled(States::name(effect), style);
            any = true;
        }
    }
    std::cout << (any ? ".\n" : " нет.\n");
}
