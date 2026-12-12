#include "distribution.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>

namespace dice {

    double DistributionRow::probability() const {
        return outcomes == 0 ? 0.0 : static_cast<double>(ways) / static_cast<double>(outcomes);
    }

    std::vector<DistributionRow> exactDistribution(const DiceSpec& spec) {
        validate(spec);

        std::map<std::int64_t, std::uint64_t> counts{ {0, 1} };
        std::uint64_t outcomes = 1;
        for (const auto& group : spec.groups) {
            for (int die = 0; die < group.count; ++die) {
                if (outcomes > std::numeric_limits<std::uint64_t>::max() /
                    static_cast<std::uint64_t>(group.sides)) {
                    throw std::overflow_error("Exact distribution exceeds 64-bit outcome counts");
                }
                std::map<std::int64_t, std::uint64_t> next;
                for (const auto& [sum, ways] : counts) {
                    for (int face = 1; face <= group.sides; ++face) {
                        next[sum + face] += ways;
                    }
                }
                counts = std::move(next);
                outcomes *= static_cast<std::uint64_t>(group.sides);
            }
        }

        std::vector<DistributionRow> rows;
        rows.reserve(counts.size());
        for (const auto& [sum, ways] : counts) {
            rows.push_back({ sum + spec.modifier, ways, outcomes });
        }
        return rows;
    }

    void writeDistributionReports(const std::filesystem::path& outputDirectory) {
        std::filesystem::create_directories(outputDirectory);
        std::ofstream csv(outputDirectory / "dice-distributions.csv");
        std::ofstream text(outputDirectory / "dice-distributions.txt");
        if (!csv || !text) {
            throw std::runtime_error("Unable to create distribution report files");
        }

        csv << "specification,total,ways,outcomes,probability\n";
        text << "Exact dice sum distributions\n"
            << "Probability is ways / all equally likely outcomes.\n\n";
        const DiceSpec specs[] = {
            {{{1, 6}}, 0}, {{{2, 6}}, 0}, {{{3, 6}}, 0},
            {{{1, 10}}, 0}, {{{2, 10}}, 0}, {{{3, 10}}, 0}
        };

        bool firstReport = true;
        for (const auto& spec : specs) {
            const auto label = toString(spec);
            const auto rows = exactDistribution(spec);
            if (!firstReport) {
                text << '\n';
            }
            firstReport = false;
            text << label << " (sum | ways | outcomes | probability)\n";
            for (const auto& row : rows) {
                csv << label << ',' << row.total << ',' << row.ways << ',' << row.outcomes
                    << ',' << std::setprecision(12) << row.probability() << '\n';
                text << row.total << " | " << row.ways << " | " << row.outcomes << " | "
                    << std::fixed << std::setprecision(6) << row.probability() * 100.0 << "%\n";
            }
        }
        if (!csv || !text) {
            throw std::runtime_error("Failed while writing distribution report files");
        }
    }

}  // namespace dice