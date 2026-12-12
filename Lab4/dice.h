#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace dice {

    struct DiceGroup {
        int count{};
        int sides{};

        friend bool operator==(const DiceGroup& lhs, const DiceGroup& rhs) {
            return lhs.count == rhs.count && lhs.sides == rhs.sides;
        }
    };

    struct DiceSpec {
        std::vector<DiceGroup> groups;
        int modifier{};

        friend bool operator==(const DiceSpec& lhs, const DiceSpec& rhs) {
            return lhs.groups == rhs.groups && lhs.modifier == rhs.modifier;
        }
    };

    DiceSpec parseDiceSpec(std::string_view text);
    std::string toString(const DiceSpec& spec);
    void validate(const DiceSpec& spec);

    template <typename UniformRandomBitGenerator>
    std::int64_t dice(const DiceSpec& spec, UniformRandomBitGenerator& engine) {
        validate(spec);

        std::int64_t total = spec.modifier;
        for (const auto& group : spec.groups) {
            std::uniform_int_distribution<int> roll(1, group.sides);
            for (int i = 0; i < group.count; ++i) {
                total += roll(engine);
            }
        }
        return total;
    }

    std::int64_t dice(const DiceSpec& spec);
    std::int64_t dice(std::string_view text);

}  // namespace dice