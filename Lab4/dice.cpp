#include "dice.h"

#include <charconv>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <system_error>

namespace dice {
    namespace {

        constexpr int kMaxDicePerGroup = 1000;
        constexpr int kMaxTotalDice = 10000;
        constexpr int kMaxSides = 1000000;

        int parsePositiveInteger(std::string_view text, std::size_t& position) {
            const auto begin = position;
            while (position < text.size() &&
                std::isdigit(static_cast<unsigned char>(text[position]))) {
                ++position;
            }
            if (begin == position) {
                throw std::invalid_argument("Expected a positive integer in dice specification");
            }

            int value{};
            const auto result = std::from_chars(text.data() + begin, text.data() + position, value);
            if (result.ec != std::errc{} || value <= 0) {
                throw std::invalid_argument("Dice count and sides must be positive integers");
            }
            return value;
        }

        int parseModifier(std::string_view text, std::size_t& position) {
            const char sign = text[position++];
            const auto begin = position;
            while (position < text.size() &&
                std::isdigit(static_cast<unsigned char>(text[position]))) {
                ++position;
            }
            if (begin == position) {
                throw std::invalid_argument("Expected an integer after modifier sign");
            }

            std::int64_t magnitude{};
            const auto result = std::from_chars(text.data() + begin, text.data() + position, magnitude);
            const auto maxMagnitude = static_cast<std::int64_t>(std::numeric_limits<int>::max()) +
                (sign == '-' ? 1 : 0);
            if (result.ec != std::errc{} || magnitude < 0 || magnitude > maxMagnitude) {
                throw std::invalid_argument("Modifier is outside the supported integer range");
            }
            if (sign == '-' && magnitude == maxMagnitude) {
                return std::numeric_limits<int>::min();
            }
            return sign == '-' ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
        }

    }  // namespace

    void validate(const DiceSpec& spec) {
        if (spec.groups.empty()) {
            throw std::invalid_argument("A dice specification must contain at least one group");
        }

        std::int64_t totalDice = 0;
        for (const auto& group : spec.groups) {
            if (group.count < 1 || group.count > kMaxDicePerGroup) {
                throw std::invalid_argument("Dice count must be between 1 and 1000");
            }
            if (group.sides < 2 || group.sides > kMaxSides) {
                throw std::invalid_argument("Dice sides must be between 2 and 1000000");
            }
            totalDice += group.count;
            if (totalDice > kMaxTotalDice) {
                throw std::invalid_argument("A specification cannot contain more than 10000 dice");
            }
        }
    }

    DiceSpec parseDiceSpec(std::string_view input) {
        std::string compact;
        compact.reserve(input.size());
        for (std::size_t i = 0; i < input.size(); ++i) {
            const auto character = static_cast<unsigned char>(input[i]);
            if (std::isspace(character)) {
                std::size_t next = i + 1;
                while (next < input.size() &&
                    std::isspace(static_cast<unsigned char>(input[next]))) {
                    ++next;
                }
                if (!compact.empty() &&
                    std::isdigit(static_cast<unsigned char>(compact.back())) &&
                    next < input.size() &&
                    std::isdigit(static_cast<unsigned char>(input[next]))) {
                    compact.push_back(' ');
                }
            }
            else {
                compact.push_back(static_cast<char>(character));
            }
        }

        if (compact.empty()) {
            throw std::invalid_argument("Dice specification cannot be empty");
        }

        DiceSpec spec;
        std::size_t position = 0;
        bool modifierSeen = false;
        while (true) {
            const int count = parsePositiveInteger(compact, position);
            if (position == compact.size() ||
                (compact[position] != 'd' && compact[position] != 'D')) {
                throw std::invalid_argument("Expected 'd' between dice count and sides");
            }
            ++position;
            const int sides = parsePositiveInteger(compact, position);
            spec.groups.push_back({ count, sides });

            if (position < compact.size() &&
                (compact[position] == '+' || compact[position] == '-')) {
                if (modifierSeen) {
                    throw std::invalid_argument("A dice specification can contain only one modifier");
                }
                spec.modifier = parseModifier(compact, position);
                modifierSeen = true;
            }
            if (position == compact.size()) {
                break;
            }
            if (compact[position] != ',') {
                throw std::invalid_argument("Expected ',' between dice groups");
            }
            ++position;
        }

        validate(spec);
        return spec;
    }

    std::string toString(const DiceSpec& spec) {
        validate(spec);
        std::string result;
        for (std::size_t i = 0; i < spec.groups.size(); ++i) {
            if (i != 0) {
                result += ',';
            }
            result += std::to_string(spec.groups[i].count);
            result += 'd';
            result += std::to_string(spec.groups[i].sides);
            if (i == 0 && spec.modifier != 0) {
                if (spec.modifier > 0) {
                    result += '+';
                }
                result += std::to_string(spec.modifier);
            }
        }
        return result;
    }

    std::int64_t dice(const DiceSpec& spec) {
        static thread_local std::mt19937 engine(std::random_device{}());
        return dice(spec, engine);
    }

    std::int64_t dice(std::string_view text) {
        return dice(parseDiceSpec(text));
    }

}  // namespace dice