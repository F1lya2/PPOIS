#include "Game.hpp"

#include <iostream>

std::vector<Game::CatacombChoice> Game::catacombChoices() const {
    using Action = CatacombAction;
    switch (state_.stage) {
        case ChapterStage::PaupersCatacombs:
            return {{"Подойти к памятнику матери", Action::ToMonument},
                    {"Пойти в восьмиугольный оссуарий", Action::ToOssuary}};
        case ChapterStage::MotherMonument:
            return {{"Вернуться на перекрёсток", Action::ToHub}};
        case ChapterStage::OctagonalOssuary: {
            std::vector<CatacombChoice> options{{"Вернуться на перекрёсток", Action::ToHub}};
            if (!state_.catacombs.skullPlaced && !state_.hero.hasItem(ItemId::StoneSkullHalf)) {
                options.emplace_back("Забрать каменную половину черепа", Action::TakeSkull);
            }
            return options;
        }
        default:
            return {};
    }
}

bool Game::performCatacombAction(CatacombAction action) {
    switch (action) {
        case CatacombAction::ToHub: state_.stage = ChapterStage::PaupersCatacombs; break;
        case CatacombAction::ToMonument: state_.stage = ChapterStage::MotherMonument; break;
        case CatacombAction::ToOssuary: state_.stage = ChapterStage::OctagonalOssuary; break;
        case CatacombAction::TakeSkull:
            if (state_.hero.addItem(ItemId::StoneSkullHalf)) {
                state_.catacombs.ossuaryCleared = true;
                std::cout << "Ты забираешь каменную половину черепа.\n";
            }
            return true;
    }
    showScene();
    return true;
}
