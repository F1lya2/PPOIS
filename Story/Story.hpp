#pragma once

#include "../Character/Character.hpp"

struct Scene {
    const char* title;
    const char* description;
};

class Story {
public:
    static const Scene& outskirts();
    static const Scene& grotto();
    static const Scene& cemetery();
    static const Scene& grandTomb();
    static void touchBlade(Character& hero);
};
