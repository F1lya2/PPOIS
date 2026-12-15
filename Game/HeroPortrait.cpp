#include "HeroPortrait.hpp"

namespace {

// Keep the reference portraits as UTF-8 terminal glyphs so the game
// can render them without loading any image files at runtime.
constexpr std::string_view WanderingAngel = R"portrait(               ░▒░░░
               ▓   ▒░
               ░▒░▒░
           ░░▒▓▒▒▒▒░░
       ░▒▒▓▓▓▓▓▓▒▒▓▓▓▓▓▒░░
      ░▓▓▓▓▓▓▓▓▓▒▓▓▒▒▒▒▒▒▒▒
      ▓▓▓▓▓▓▓▓▒▓▓▒▒▒▒▒▒▒▒▒▒░
 ░▒▓▓▓▓▒▓▓▒▓▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒
░▓▓▓▓▓▓▓▓▓▓▓▒▓▒▓▒▒▒▒▒▒▒▒▒▒▒▒░
░▓▒▒▒▒▒▒▒░▓▓▒▓▒▒▓▒▒▒▒▒▓▒▒▓▒▒▒
 ▒▒▒▒▒▒▒▒▒▒▓▒▓▓▒▓▓▒▒▒▒▓▒▒▓▓▒░░
 ░▓▒▒▓▒▒░░▒▒▒▒▓▓▒▒▒▒▒▒▓░░▓▒░
  ▒▒▓▓▒▒ ░▓▓▓▒▒▒▒▒▒▒▒▒▒░░▒▓░
   ▒▒▒▒▒ ░▓▓▓▒▒░░░▒▒▓▓▓▒░▓▓▒
    ▒▒▒░ ░▓▓▓▒▒   ░▒▓▓▓▒░▒▒░
     ░▒   ▓▓▒▒░    ▒▒▓▓░  ░▒
          ▒▓▓▓     ▒▒▒▒    ░▒
          ░▓▓░     ▒▒▒░     ░▒
          ░▓▓▒     ░▒▒░      ▒▒▒
          ▒▓▓░       ░░     ░▒▓▒
          ░░░          ░░░░░░░
)portrait";

constexpr std::string_view Seer = R"portrait(        ░░▒▓▒░
       ░▒▒▒▓▓▓▓
      ░▒▒▒▒▓▓▓▒▒░
    ░▒▒▒▒▒▒▒▒▒▒▒▓▒░
   ▒▒▒░░░▒▓▓▓▒▒▒▓▓█▒
  ░▒▒▒░░░▒▒▒▒▓░▒▒▒▓█░
  ▓▓▒▒▒▒▒▒▒░▒▓█▓▓▓██▓
 ░▒▓▓█▓▓▒▒▒░▒▒▓▓████▓░
  ▒▓▓▓▒▓▒▒░░▒▒▒▒█▓██▓░
  ▒▓▒▒▒▓▒▒░░░▒▒▒▓▒▓▓▓░
  ░▒▒▓▒▓▒░░░░▒▓▒▓▓▓█▓░
   ░▒▒▓▒▒░░░░░▒▒▒▒▒▒▒░
   ░▒▒▒▒▒░░░░░▒▒▒░░░░░
   ▒░░░▒▒░░░░░░▒░░░▒▒░
   ▒▒░▒░░▒▒░▒▒░▒▒░▒▓▓▒
   ▒▒▒▒░▒▒▒▒▒▒▒▒▒░▒▓▓▓
  ░▒▒░▒░▒▒▒░▒░░▒▒░▒▒▓▒░
 ░▓▒▒▒▒░▒▒▒░▒░▒▒▒░▒▒▓▒▒
 ▒▒▒▒▒░░▒▓▒░▒▒░▒▒▒▒▒▒▒▒░
 ▒▒▒▒░░▓▒▒▒░░▒▒░░░░░▒▓▓▓▒
 ░░   ░░░░░   ░▒▒▒   ░░░░░
)portrait";

}

std::string_view heroPortrait(HeroId id) {
    switch (id) {
        case HeroId::WanderingAngel: return WanderingAngel;
        case HeroId::Seer: return Seer;
        default: return {};
    }
}
