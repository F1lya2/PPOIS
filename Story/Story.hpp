#pragma once

#include "../Character/Character.hpp"

#include <array>
#include <string_view>

struct Scene {
    const char* title;
    const char* description;
};

struct MonumentText {
    std::string_view inscription;
    std::string_view instruction;
    std::string_view prayer;
};

class Story {
public:
    static const Scene& outskirts();
    static const Scene& grotto();
    static const Scene& cemetery();
    static const Scene& cryptEntrance();
    static const Scene& paupersCatacombs();
    static const Scene& catacombsExit();
    static const Scene& embodimentOfDecay();
    static const Scene& bonePile();
    static const Scene& farTunnel();
    static const Scene& stoneHunters();
    static const Scene& bonebreakerHall();
    static const Scene& octagonalOssuary();
    static const Scene& motherMonument();
    static const MonumentText& motherMonumentText();
    static const Scene& lonelyKnight();
    static const std::array<std::string_view, 4>& knightLines();
    static const Scene& grandTomb();
    static void touchBlade(Character& hero);
};
