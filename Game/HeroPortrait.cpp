#include "HeroPortrait.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <thread>

#if defined(_WIN32)
#include <io.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {
bool animatePortrait(const std::ostream& out) {
    if (&out != &std::cout || std::getenv("NO_ANIMATION") != nullptr) {
        return false;
    }
    const char* term = std::getenv("TERM");
    if (term && std::string_view(term) == "dumb") {
        return false;
    }
#if defined(_WIN32)
    return ::_isatty(::_fileno(stdout)) != 0;
#elif defined(__unix__) || defined(__APPLE__)
    return ::isatty(STDOUT_FILENO) != 0;
#else
    return false;
#endif
}
}

std::ostream& operator<<(std::ostream& out, const HeroPortraitView& portrait) {
    if (!animatePortrait(out)) {
        return out << portrait.text;
    }
    constexpr auto rowDelay = std::chrono::milliseconds(70);
    auto text = portrait.text;
    while (!text.empty() && out) {
        const auto newline = text.find('\n');
        const auto count = newline == std::string_view::npos ? text.size() : newline + 1;
        out << text.substr(0, count) << std::flush;
        text.remove_prefix(count);
        if (!text.empty() && out) {
            std::this_thread::sleep_for(rowDelay);
        }
    }
    return out;
}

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

constexpr std::string_view ChildSeeker = R"portrait(             ░▒▒
            ▒▒▒▒▒░
           ▒▓▓▓▓▓▓░
          ▒▓█▓▓██▓▓░░
         ░▒▒▓▓▓█▓▓▓░
       ░▒▒▒▓▒██▓▓▓▓▒▓▒░
      ░▒▒▓▒▒▓▓█▒▒▓▓▓▓▓▓▓░
     ░▒▓▒▒▓▒▒▓▓▒▒▓▒▒▒▓▓▒▒▒░
     ░▓█▓▓▓▓▓▓▓▓█▓▓▓▓▓▓▓░
     ▒▓▓▓█▓███▓▓▓▓▓▓████▓░
    ░▓▓▓▓▓▓▓▓▓▓▓▓▓█▓█▓█▓▓▓
     ▒▓▓▓▓▓▓▓▓▓▓▓▓█▓▓█▓▓█▓▒
    ░▓▓▓▓▓▒▒▓▓▓█▓▓█▓▓▓▓▓▓█▓░
    ░▓▒▓▓▓██▓▓█▓▓▓██▓▓█▓▓█▓▓░
     ▒▓▓▓▓▓▓▓▓▓██▓▓█▓████▒░
     ░▓▓▓▓▓▓█▓▓▓█▓▓██▓██▓▓
      ▒▓█▓▓▓▓▓▓▓█▓▓██▓███▓
      ▒▓█▓▒▓▓▓▓▓▓█▓▓██▓██▒
      ▓▓▓▓▓▒▓▓▓▓▓█▓▓██▓▓██░
      ▒▒▓▓▒▒▒▓▒▒▒▓█▓██▓▓▓█▒
      ▒▓▓▓▒▒▒▓▒▒▒▓▓▒▒▓▒▒▒░
        ░░ ▒██░ ░▓▓
         ░▒▓▓▒░ ▒▓▓▒░
                  ░▒▒
)portrait";

constexpr std::string_view FallenHero = R"portrait(               ░       ░░
               ░░ ░░  ░░
                ░▒▓▒░░░
                 ▒▓▓▓▒
             ░▒▒▓███▓▒░░
           ░▒███████████▒
           █████████████▓▒
          ▓██████████████▓▒
         ░███████▓▓███▓▓█▓▒░
         ▓████▓█▓▓███▓▓▓█▓▒▒
        ▒████▓██▓█████▓▓▒█▒▒
       ░████▓██▓██████▓▓▒▓▓░
      ░███▓▓██▓████▓██▓▓▓▓▓▒
     ░███▓▓██▓▓███▓██▓█▓▓██▒
  ░▒▓███▓▓█▓▓████▓▓▓█▓█▓▒▒█░
 ░▒▓███▓▓▓███████  ▓███▓▒ ▓▒
    ▒▓█▓████████▓  ▒█▓▓▓░ ▒▓
       ░███████▓▓  ▓█▓▒▒░  ▓▒
       ▒████▒▓▓▓▒  ▒▓▓▓▓   ▒▓
            ░▓█▓▒  ▓█▓▓▒    ▓▒
             ███▒  ░██▓▓    ▒▓
             ▓█▓    ▓█▓░     ▓░
            ░██▓    ▓█▓▒     ▒▓
          ▒▒▒▒▒░     ▓█▓░     ▒
)portrait";

constexpr std::string_view PrincessNail = R"portrait(                     ░░░░░░░
                    ░▒▒▒▒░▒▒▒▒░
                  ░░░░░░▒░▒▒░▒▒
                ░░░░ ░░░░░   ░
               ░░░░ ░░░░░  ░░░
  ▓▒         ░░░░░░░░░░░░ ░░░░░
  ▒░        ░░░░░░░░ ░░░▒▒░░░░░
░▒▓▓░       ░░░░░    ░  ░▒░░░░
░▓██▓▓░         ░▒▒░     ░░░░ ░
░▓▓▓███▓▒▒▒░▒▓▒▓▓██▓▓░
 ▒█░ ▓█████▓▓▓▓▓█▓██▓█▒
 ░█░ ░▓██▓█▓████████▓▓█▓
 ░█░  ░█████▓▓▓██████████░
 ▒█░    ▓█▓█░  ▒█████████▓
 ▒█░     ▓▒▒     ░▓███████▓
 ▒█░     ░░     ░░░▓████▓▓█▓
 ▓█       ░ ░▒▓████▓██▓█▓███▒
 ▓█        ░█████████▓██████▓
 ▓█        ░████▓▒▒▒▓████▓░░
 ▓█         ▒███    ▒███▓    ░
 ▓█         ░███    ▒███▒▒▒▓███░
 ▓█          ███    ▓███████████▓▒
 ▓█    ░░░  ░███▓   ▓███▓▒░    ░▒▓
 ▒▒      ░▒▒▓▓██▓░
)portrait";

}

HeroPortraitView heroPortrait(HeroId id) {
    switch (id) {
        case HeroId::WanderingAngel: return WanderingAngel;
        case HeroId::Seer: return Seer;
        case HeroId::ChildSeeker: return ChildSeeker;
        case HeroId::FallenHero: return FallenHero;
        case HeroId::PrincessNail: return PrincessNail;
        default: return {};
    }
}
