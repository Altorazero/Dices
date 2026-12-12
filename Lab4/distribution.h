#pragma once

#include "dice.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace dice {

    struct DistributionRow {
        std::int64_t total{};
        std::uint64_t ways{};
        std::uint64_t outcomes{};

        double probability() const;
    };

    std::vector<DistributionRow> exactDistribution(const DiceSpec& spec);
    void writeDistributionReports(const std::filesystem::path& outputDirectory);

}  // namespace dice