#include "Game.hpp"

std::vector<Game::CatacombChoice> Game::catacombChoices() const {
    using Action = CatacombAction;
    switch (state_.stage) {
        case ChapterStage::PaupersCatacombs:
            return {{"Подойти к памятнику матери", Action::ToMonument},
                    {"Пойти в восьмиугольный оссуарий", Action::ToOssuary}};
        case ChapterStage::MotherMonument:
        case ChapterStage::OctagonalOssuary:
            return {{"Вернуться на перекрёсток", Action::ToHub}};
        default:
            return {};
    }
}

bool Game::performCatacombAction(CatacombAction action) {
    switch (action) {
        case CatacombAction::ToHub: state_.stage = ChapterStage::PaupersCatacombs; break;
        case CatacombAction::ToMonument: state_.stage = ChapterStage::MotherMonument; break;
        case CatacombAction::ToOssuary: state_.stage = ChapterStage::OctagonalOssuary; break;
    }
    showScene();
    return true;
}
