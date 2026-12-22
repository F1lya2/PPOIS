#include "Character/Character.hpp"
#include "Combat/Combat.hpp"
#include "Console.hpp"
#include "Dialogue/Dialogue.hpp"
#include "Game/BattleFeedback.hpp"
#include "Game/CatacombBattle.hpp"
#include "Game/HeroPortrait.hpp"
#include "Game/SkeletonBattle.hpp"
#include "SaveFile/SaveFile.hpp"
#include "Story/Story.hpp"

#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
void expect(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

class ConsoleSession {
public:
    explicit ConsoleSession(const std::string& keys)
        : input_(keys), oldInput_(std::cin.rdbuf(input_.rdbuf())),
          oldOutput_(std::cout.rdbuf(output_.rdbuf())) {}

    ~ConsoleSession() {
        std::cin.rdbuf(oldInput_);
        std::cout.rdbuf(oldOutput_);
    }

    ConsoleSession(const ConsoleSession&) = delete;
    ConsoleSession& operator=(const ConsoleSession&) = delete;

    std::string output() const { return output_.str(); }

private:
    std::istringstream input_;
    std::ostringstream output_;
    std::streambuf* oldInput_;
    std::streambuf* oldOutput_;
};

void characterAndStates() {
    for (int index = 0; index < static_cast<int>(HeroId::Count); ++index) {
        const auto id = static_cast<HeroId>(index);
        const Character hero{id};
        const auto& starting = item(profile(id).startingItem);
        expect(hero.id() == id && hero.hp() == hero.maxHp(), "hero starts at full HP");
        expect(hero.inventory().size() == 1 && hero.hasItem(starting.id), "starting inventory");
        expect(hero.weapon().id == (starting.isWeapon ? starting.id : ItemId::None), "starting weapon");
        for (int number = 0; number < static_cast<int>(Stat::Count); ++number) {
            expect(hero.stat(static_cast<Stat>(number)) == profile(id).modifiers.at(number), "base stat");
            expect(*statName(static_cast<Stat>(number)) != '\0', "stat has a label");
        }
        expect(!heroPortrait(id).empty(), "each hero has a portrait");
    }

    Character hero{HeroId::WanderingAngel};
    expect(!hero.addItem(ItemId::None) && !hero.addItem(ItemId::SerpentFang), "inventory rejects invalid or duplicate items");
    expect(!hero.discard(ItemId::Bonebreaker) && !hero.equip(ItemId::Bonebreaker), "absent item cannot be used");
    expect(hero.addItem(ItemId::SeveredFinger) && !hero.equip(ItemId::SeveredFinger), "passive item is not a weapon");
    expect(hero.stat(Stat::Dexterity) == 1 && hero.stat(Stat::Charisma) == 0, "passive stat modifiers");
    expect(hero.discard(ItemId::SeveredFinger) && hero.stat(Stat::Dexterity) == -1, "discard removes modifier");
    expect(hero.discard(ItemId::SerpentFang) && hero.weapon().id == ItemId::None, "discard unequips a weapon");
    expect(!hero.spendWhistle(), "whistle requires the sword");
    hero.takeDamage(-3);
    expect(hero.hp() == 13, "negative damage is ignored");
    hero.takeDamage(100);
    expect(hero.hp() == 0, "damage clamps at zero");
    hero.recover();
    expect(hero.hp() == 13, "recover restores total HP");
    expect(Character::formatHealthBar(5, 10, 4) == "[██░░] 5/10", "health bar scales");
    expect(Character::formatHealthBar(-3, 0, 0) == "[░] 0/1", "health bar clamps invalid bounds");
    expect(Character::formatHealthBar(99, 10, 100).size() == 98, "health bar clamps oversized width");
    expect(check(2, 2) && !check(1, 2), "difficulty check includes equality");

    for (int number = 0; number < static_cast<int>(Effect::Count); ++number) {
        const auto effect = static_cast<Effect>(number);
        expect(*States::name(effect) != '\0', "effect has a label");
        hero.states().add(effect);
    }
    expect(*States::name(Effect::Count) == '\0', "sentinel label is empty");
    hero.dawn();
    const Character& current = hero;
    expect(current.states().has(Effect::Curse) && current.states().has(Effect::Poisoned), "dawn preserves persistent conditions");
    expect(!current.states().has(Effect::Frightened) && !current.states().has(Effect::WeakToBanishment), "dawn clears timed conditions");
    std::ostringstream output;
    output << heroPortrait(HeroId::Count);
    expect(output.str().empty() && heroPortrait(HeroId::Count).empty(), "sentinel has no portrait");
}

void combatRules() {
    Character hero{HeroId::WanderingAngel};
    Opponent enemy{30, 10, true};
    Combat combat(hero, enemy);
    expect(!combat.frighteningWhistle(5), "wrong weapon cannot whistle");
    expect(combat.attack(1, 20, 4) == 0 && combat.attack(20, 20, -1) == 0, "attack rejects misses and negative damage");
    expect(combat.attack(10, 1, 4) == 4 && enemy.states.has(Effect::Poisoned), "fang poisons");
    expect(combat.targetResistsBanishment(10, 1, 10), "normal banishment check");
    hero.addItem(ItemId::WhistlingDeath);
    expect(hero.equip(ItemId::WhistlingDeath), "sword equip");
    expect(!combat.frighteningWhistle(-1) && !combat.frighteningWhistle(6), "whistle range");
    expect(combat.frighteningWhistle(5) && !combat.frighteningWhistle(5), "whistle once per day");
    expect(combat.attack(1, 10, 4) == 8, "advantage and extra damage against undead");
    expect(enemy.states.has(Effect::WeakToBanishment) && !combat.targetResistsBanishment(20, 1, 10), "undead has disadvantage");
    combat.defend();
    expect(combat.receiveAttack(5) == 2, "defending halves damage");
    combat.beginHeroTurn();
    expect(!enemy.states.has(Effect::Frightened) && combat.receiveAttack(5) == 5, "turn clears defending and fright");
    combat.dawn();
    expect(!hero.whistleUsed() && !enemy.states.has(Effect::WeakToBanishment), "combat dawn resets both participants");
    expect(combat.attack(20, 20, 100) == 18 && combat.receiveAttack(5) == 0, "lethal damage clamps and stops retaliation");

    Opponent living{30, 10, false};
    Combat livingCombat(hero, living);
    expect(livingCombat.attack(20, 20, 4) == 6 && !living.states.has(Effect::WeakToBanishment), "living target takes ordinary sword damage");
}

void dialogueAndConsole() {
    Character hero{HeroId::WanderingAngel};
    const std::vector<DialogueNode> nodes{
        {"Entry", {{"Strength", 1, Stat::Strength, 2, -3}, {"Dexterity", 1, Stat::Dexterity, 2, -4}}},
        {"Passed", {{"Finish", -5}}}
    };
    {
        ConsoleSession session{"bad\n9\n1 trailing\n 1 \n1\n"};
        expect(Dialogue::run(nodes, hero) == 5, "successful check reaches next node");
        expect(session.output().find("Введите номер") != std::string::npos, "invalid input is reported");
        expect(session.output().find("Passed") != std::string::npos, "next node is shown");
    }
    {
        ConsoleSession session{"2\n"};
        expect(Dialogue::run(nodes, hero) == 4, "failed check uses failed node");
    }
    {
        ConsoleSession session{""};
        expect(Dialogue::run(nodes, hero) == 0 && Dialogue::run({}, hero) == 0, "EOF and empty dialogue terminate");
    }
    {
        ConsoleSession session{""};
        Console::fadeLine({});
        showBattleHealthDrop("Hero: ", 3, 1, 4);
        expect(session.output() == "Hero: [███░░░░░░░] 1/4\n", "health feedback shows final frame");
    }
}

void saveRoundTrip() {
    namespace fs = std::filesystem;
    const auto path = fs::current_path() / "unit-roundtrip.sav";
    const SaveFile save{path.string()};
    GameState original;
    original.stage = ChapterStage::FarTunnel;
    Story::touchBlade(original.hero);
    original.hero.addItem(ItemId::WhistlingDeath);
    original.hero.addItem(ItemId::SeveredFinger);
    original.hero.addItem(ItemId::Bonebreaker);
    original.hero.equip(ItemId::WhistlingDeath);
    original.hero.spendWhistle();
    original.hero.takeDamage(3);
    original.knightSearched = true;
    original.catacombs = {true, true, true, true, true, true};
    expect(save.write(original), "save can be written");
    expect(!fs::exists(path.string() + ".tmp"), "temporary file is removed after success");
    GameState loaded;
    expect(save.read(loaded), "current save is readable");
    expect(loaded.stage == original.stage && loaded.hero.hp() == original.hero.hp(), "stage and HP round trip");
    expect(loaded.knightSearched && loaded.catacombs.skullPlaced && loaded.catacombs.blessed
           && loaded.catacombs.ossuaryCleared && loaded.catacombs.hunterDefeated
           && loaded.catacombs.bonebreakerTaken && loaded.catacombs.bossDefeated, "quest flags round trip");
    expect(loaded.hero.inventory() == original.hero.inventory()
           && loaded.hero.weapon().id == ItemId::WhistlingDeath && loaded.hero.whistleUsed()
           && loaded.hero.states().has(Effect::Curse), "inventory, equipped item and curse round trip");

    const std::initializer_list<std::string_view> badSaves{
        "WRONG 3\n", "VERMIS_SAVE 4\n",
        "VERMIS_SAVE 3\n10 0 0 0 0 0\n0\n0 0 0 0 0 0\n0\n",
        "VERMIS_SAVE 3\n9 0 12 0 0 0\n0\n0 0 0 0 0 0\n0\n",
        "VERMIS_SAVE 3\n6 0 12 0 0 0\n0\n1 0 0 0 0 0\n1 99\n",
        "VERMIS_SAVE 3\n6 0 12 0 0 0\n0\n1 0 0 0 0 0\n1",
        "VERMIS_SAVE 3\n6 0 12 3 0 0\n0\n0 0 0 0 0 0\n0\n",
        "VERMIS_SAVE 1\n1 0 12 0 0 0\n0 unexpected\n",
    };
    for (std::string_view invalid : badSaves) {
        std::ofstream(path) << invalid;
        expect(!save.read(loaded) && loaded.stage == original.stage, "invalid read leaves state unchanged");
    }
    std::ofstream(path) << "VERMIS_SAVE 1\n1 0 12 1 0 0\n1 1\n";
    expect(save.read(loaded) && !loaded.knightSearched && loaded.stage == ChapterStage::Cemetery, "version 1 loads");
    std::ofstream(path) << "VERMIS_SAVE 2\n5 0 12 1 0 0\n1\n2 1 7\n";
    expect(save.read(loaded) && loaded.knightSearched && loaded.hero.hasItem(ItemId::SeveredFinger), "version 2 loads");
    fs::remove(path);
    expect(!save.read(loaded), "missing save is rejected");
    fs::create_directory(path);
    expect(!save.write(original) && !fs::exists(path.string() + ".tmp"), "failed rename cleans temporary save");
    expect(!SaveFile{(path / "missing" / "child.sav").string()}.write(original), "bad output path fails");
    fs::remove(path);
}

std::string repeatChoice(char choice, int times) {
    std::string result;
    for (int i = 0; i < times; ++i) {
        result += choice;
        result += '\n';
    }
    return result;
}

void encounters() {
    std::mt19937 rng{10};
    {
        Character hero{HeroId::WanderingAngel};
        ConsoleSession session{"2\n2\n2\n"};
        expect(fightSkeleton(hero, rng) == BattleResult::Interrupted && hero.hp() == 10, "skeleton guarding and EOF");
        expect(session.output().find("Скелет открыт для контратаки") != std::string::npos, "heavy block opens counterattack");
    }
    {
        Character hero{HeroId::WanderingAngel};
        ConsoleSession session{repeatChoice('2', 25)};
        expect(fightSkeleton(hero, rng) == BattleResult::Defeat && hero.hp() == 0, "passive skeleton defeat");
    }
    {
        Character hero{HeroId::FallenHero};
        hero.addItem(ItemId::WhistlingDeath);
        hero.equip(ItemId::WhistlingDeath);
        ConsoleSession session{"2\n2\n2\n" + repeatChoice('1', 20)};
        expect(fightSkeleton(hero, rng) == BattleResult::Victory, "seeded skeleton victory");
    }
    {
        Character hero{HeroId::FallenHero};
        hero.addItem(ItemId::WhistlingDeath);
        hero.equip(ItemId::WhistlingDeath);
        ConsoleSession session{repeatChoice('1', 20)};
        expect(fightCatacombEnemy(hero, CatacombEnemy::OssuaryGuard, rng) == BattleResult::Victory, "seeded ossuary victory");
    }
    {
        Character hero{HeroId::WanderingAngel};
        ConsoleSession session{repeatChoice('2', 25)};
        expect(fightCatacombEnemy(hero, CatacombEnemy::StoneHunter, rng) == BattleResult::Defeat, "passive hunter defeat");
    }
    {
        Character hero{HeroId::Seer};
        ConsoleSession session{"3\n1\n4\n2\n"};
        expect(fightCatacombEnemy(hero, CatacombEnemy::Abomination, rng) == BattleResult::Interrupted, "boss can be interrupted");
        expect(session.output().find("облако рассеивается") != std::string::npos, "holding breath avoids poison");
        expect(session.output().find("уходишь с линии выпада") != std::string::npos, "reposition avoids the lunge");
    }
    {
        Character hero{HeroId::FallenHero};
        hero.addItem(ItemId::WhistlingDeath);
        hero.equip(ItemId::WhistlingDeath);
        rng.seed(10);
        ConsoleSession session{"5\n1\n4\n1\n3\n1\n4\n1\n3\n1\n4\n1\n"};
        expect(fightCatacombEnemy(hero, CatacombEnemy::Abomination, rng) == BattleResult::Victory, "seeded boss victory");
        expect(hero.whistleUsed() && session.output().find("Свист сбивает") != std::string::npos, "boss whistle is used");
        expect(session.output().find("броня трескается") != std::string::npos, "boss second phase");
    }
}

void terminalEffects() {
    using namespace std::chrono_literals;
    Console::printHeading("Заголовок", TextStyle::Knight);
    Console::pauseFor(1ms);
    Console::typeLine("Ёж", TextStyle::Cold, 1ms);
    Console::typeLine("Plain", TextStyle::Default, 1ms);
    Console::blinkLine("Blink", TextStyle::Victory);
    Console::shakeLine("Shake", TextStyle::Danger);
    Console::fadeLine({"Full", "Low"});
    std::cout << HeroPortraitView{"Top\nBottom"};
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--terminal") {
            terminalEffects();
            return 0;
        }
        characterAndStates();
        dialogueAndConsole();
        saveRoundTrip();
        combatRules();
        encounters();
        std::cout << "Unit tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Unit test failed: " << error.what() << '\n';
        return 1;
    }
}
