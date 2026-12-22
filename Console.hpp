#pragma once

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

enum class TextStyle { Default, Forest, Cold, Curse, Danger, Victory, Knight };

class Console {
public:
    static void printStyled(std::string_view text, TextStyle style);
    static void printHeading(std::string_view title, TextStyle style, std::string_view border = "==");
    static void pauseFor(std::chrono::milliseconds duration);
    static void typeLine(std::string_view text, TextStyle style = TextStyle::Default,
                         std::chrono::milliseconds interval = std::chrono::milliseconds{65});
    static void typeDescription(std::string_view text, TextStyle style = TextStyle::Default);
    static void blinkLine(std::string_view text, TextStyle style = TextStyle::Danger);
    static void shakeLine(std::string_view text, TextStyle style);
    static void fadeLine(const std::vector<std::string>& frames);

    // Ноль означает, что поток ввода закрыт.
    static int choose(const std::vector<std::string>& options) {
        for (std::size_t i = 0; i < options.size(); ++i) {
            std::cout << i + 1 << ". " << options[i] << '\n';
        }

        std::string line;
        while (std::cout << "> " && std::getline(std::cin, line)) {
            std::istringstream input(line);
            int number = 0;
            char extra = '\0';
            if (input >> number && !(input >> extra) && number > 0 &&
                static_cast<std::size_t>(number) <= options.size()) {
                return number;
            }
            std::cout << "Введите номер пункта от 1 до " << options.size() << ".\n";
        }
        return 0;
    }
};
