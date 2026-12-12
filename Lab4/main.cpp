#include "dice.h"
#include "distribution.h"

#include <charconv>
#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

    template <typename Integer>
    Integer parseInteger(std::string_view text, const char* name) {
        Integer value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
            throw std::invalid_argument(std::string("Invalid ") + name + ": " + std::string(text));
        }
        return value;
    }

    void printUsage(const char* program) {
        std::cout << "Usage:\n"
            << "  " << program << " <specification> [--rolls N] [--seed N]\n"
            << "  " << program << " --analyze [output-directory]\n";
    }

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2 || std::string_view(argv[1]) == "--help") {
            printUsage(argv[0]);
            return argc < 2 ? 1 : 0;
        }

        if (std::string_view(argv[1]) == "--analyze") {
            const std::string outputDirectory = argc >= 3 ? argv[2] : "reports";
            if (argc > 3) {
                throw std::invalid_argument("--analyze accepts at most one output directory");
            }
            dice::writeDistributionReports(outputDirectory);
            std::cout << "Wrote exact distribution reports to " << outputDirectory << '\n';
            return 0;
        }

        const auto spec = dice::parseDiceSpec(argv[1]);
        int rolls = 1;
        std::optional<std::uint32_t> seed;
        for (int i = 2; i < argc; ++i) {
            const std::string_view option(argv[i]);
            if (option == "--rolls" && i + 1 < argc) {
                rolls = parseInteger<int>(argv[++i], "roll count");
                if (rolls < 1 || rolls > 1000000) {
                    throw std::invalid_argument("Roll count must be between 1 and 1000000");
                }
            }
            else if (option == "--seed" && i + 1 < argc) {
                seed = parseInteger<std::uint32_t>(argv[++i], "seed");
            }
            else {
                throw std::invalid_argument("Unknown or incomplete option: " + std::string(option));
            }
        }

        if (seed) {
            std::mt19937 engine(*seed);
            for (int i = 0; i < rolls; ++i) {
                std::cout << dice::dice(spec, engine) << '\n';
            }
        }
        else {
            for (int i = 0; i < rolls; ++i) {
                std::cout << dice::dice(spec) << '\n';
            }
        }
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 2;
    }
    return 0;
}