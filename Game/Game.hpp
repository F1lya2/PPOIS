#pragma once

#include "../SaveFile/SaveFile.hpp"

#include <utility>
#include <vector>

enum class CatacombEnemy;

class Game {
public:
    void run();

private:
    bool selectHero();
    void playChapter();
    void showScene() const;
    void showChapterSummary() const;
    bool chooseAtCemetery();
    void talkToKnight();
    void openInventory();
    void showHero() const;

    enum class CatacombAction { ToHub, ToMonument, ToOssuary, TakeSkull, PlaceSkull, Pray, ToTreasure, TakeBonebreaker, ToTunnel, ChallengeBoss, ToExit };
    using CatacombChoice = std::pair<const char*, CatacombAction>;
    std::vector<CatacombChoice> catacombChoices() const;
    bool performCatacombAction(CatacombAction action);
    bool winCatacombBattle(CatacombEnemy enemy);

    GameState state_;
    SaveFile save_{"vermis.sav"};
};
