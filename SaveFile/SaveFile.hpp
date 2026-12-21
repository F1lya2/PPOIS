#pragma once

#include "../Character/Character.hpp"

#include <string>

enum class ChapterStage { Outskirts, Cemetery, BladeLeft, BladeTaken, GrandTomb, CryptEntrance, PaupersCatacombs,
                          MotherMonument, OctagonalOssuary, BonebreakerHall, FarTunnel, CatacombsExit };

struct CatacombProgress {
    bool ossuaryCleared = false;
    bool skullPlaced = false;
    bool blessed = false;
    bool hunterDefeated = false;
    bool bonebreakerTaken = false;
    bool bossDefeated = false;
};

struct GameState {
    Character hero{HeroId::WanderingAngel};
    ChapterStage stage = ChapterStage::Outskirts;
    bool knightSearched = false;
    CatacombProgress catacombs{};
};

class SaveFile {
public:
    explicit SaveFile(std::string path);

    bool write(const GameState& state) const;
    bool read(GameState& state) const;

private:
    std::string path_;
};
