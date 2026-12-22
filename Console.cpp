#include "Console.hpp"

#include <array>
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
        case TextStyle::Victory: return "\x1b[92m";
        case TextStyle::Knight: return "\x1b[33m";
        case TextStyle::Default: return {};
    }
    return {};
}

void redrawLine(std::string_view text, TextStyle style, std::size_t indent = 0) {
    std::cout << "\r\x1b[2K" << std::string(indent, ' ');
    Console::printStyled(text, style);
    std::cout << std::flush;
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

void Console::printHeading(std::string_view title, TextStyle style, std::string_view border) {
    std::cout << '\n' << border << ' ';
    printStyled(title, style);
    std::cout << ' ' << border << '\n';
}

void Console::pauseFor(std::chrono::milliseconds duration) {
    if (!supportsEffects()) {
        return;
    }
    std::cout << std::flush;
    std::this_thread::sleep_for(duration);
}

void Console::typeLine(std::string_view text, TextStyle style,
                       std::chrono::milliseconds interval) {
    if (!supportsEffects()) {
        std::cout << text << '\n';
        return;
    }

    const std::string_view code = color(style);
    std::cout << code;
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
            std::this_thread::sleep_for(interval);
        }
        start = end;
    }
    if (!code.empty()) {
        std::cout << "\x1b[0m";
    }
    std::cout << '\n';
}

void Console::typeDescription(std::string_view text, TextStyle style) {
    using namespace std::chrono_literals;
    typeLine(text, style, 5ms);
}

void Console::blinkLine(std::string_view text, TextStyle style) {
    if (!supportsEffects()) {
        std::cout << text << '\n';
        return;
    }

    using namespace std::chrono_literals;
    for (int flash = 0; flash < 3; ++flash) {
        redrawLine(text, style);
        std::this_thread::sleep_for(400ms);
        std::cout << "\r\x1b[2K" << std::flush;
        std::this_thread::sleep_for(250ms);
    }
    redrawLine(text, style);
    std::cout << '\n';
}

void Console::shakeLine(std::string_view text, TextStyle style) {
    if (!supportsEffects()) {
        std::cout << text << '\n';
        return;
    }

    using namespace std::chrono_literals;
    constexpr std::array<std::size_t, 6> offsets{0, 3, 1, 4, 2, 0};
    for (std::size_t frame = 0; frame < 25; ++frame) {
        redrawLine(text, style, offsets[frame % offsets.size()]);
        std::this_thread::sleep_for(80ms);
    }
    redrawLine(text, style);
    std::cout << '\n';
}

void Console::fadeLine(const std::vector<std::string>& frames) {
    if (frames.empty()) {
        return;
    }
    if (!supportsEffects()) {
        std::cout << frames.back() << '\n';
        return;
    }

    using namespace std::chrono_literals;
    redrawLine(frames.front(), TextStyle::Danger);
    std::this_thread::sleep_for(100ms);
    redrawLine(frames.front(), TextStyle::Default);
    std::this_thread::sleep_for(75ms);

    for (const std::string& frame : frames) {
        redrawLine(frame, TextStyle::Danger);
        std::this_thread::sleep_for(55ms);
    }
    redrawLine(frames.back(), TextStyle::Default);
    std::cout << '\n';
}
