#include "Console.hpp"

#include <chrono>
#include <cstdlib>
#include <thread>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {
bool supportsEffects() {
#if defined(__unix__) || defined(__APPLE__)
    const char* term = std::getenv("TERM");
    return std::getenv("NO_COLOR") == nullptr && term != nullptr &&
           std::string_view(term) != "dumb" && ::isatty(STDOUT_FILENO);
#else
    return false;
#endif
}

std::string_view color(TextStyle style) {
    switch (style) {
        case TextStyle::Forest: return "\x1b[32m";
        case TextStyle::Cold: return "\x1b[96m";
        case TextStyle::Curse: return "\x1b[95m";
        case TextStyle::Danger: return "\x1b[91m";
        case TextStyle::Default: return {};
    }
    return {};
}
}

void Console::printStyled(std::string_view text, TextStyle style) {
    const std::string_view code = color(style);
    if (code.empty() || !supportsEffects()) {
        std::cout << text;
        return;
    }
    std::cout << code << text << "\x1b[0m";
}

void Console::pauseFor(std::chrono::milliseconds duration) {
    if (!supportsEffects()) {
        return;
    }
    std::cout << std::flush;
    std::this_thread::sleep_for(duration);
}

void Console::typeLine(std::string_view text) {
    if (!supportsEffects()) {
        std::cout << text << '\n';
        return;
    }

    using namespace std::chrono_literals;
    std::size_t start = 0;
    while (start < text.size()) {
        // Write all bytes of a UTF-8 character before pausing.
        std::size_t end = start + 1;
        while (end < text.size() &&
               (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) {
            ++end;
        }
        std::cout << text.substr(start, end - start) << std::flush;
        if (end < text.size()) {
            std::this_thread::sleep_for(65ms);
        }
        start = end;
    }
    std::cout << '\n';
}

void Console::blinkLine(std::string_view text) {
    if (!supportsEffects()) {
        std::cout << text << '\n';
        return;
    }

    using namespace std::chrono_literals;
    for (int flash = 0; flash < 3; ++flash) {
        printStyled(text, TextStyle::Danger);
        std::cout << std::flush;
        std::this_thread::sleep_for(400ms);
        std::cout << "\r\x1b[2K" << std::flush;
        std::this_thread::sleep_for(250ms);
    }
    printStyled(text, TextStyle::Danger);
    std::cout << '\n';
}
