#include "ArchipelagoEventKeys.h"
#include <cstring>
#include <regex>
#include <stdexcept>

namespace Randomizer {
namespace ArchipelagoEventKeys {
namespace {

constexpr int kMaxInitialStuntStarCheckNumber = 20;

} // anonymous namespace

int GetStuntStarCheckNumber(int starId) {
    const int checkNumber = starId + 1;
    return checkNumber >= 1 && checkNumber <= kMaxInitialStuntStarCheckNumber
        ? checkNumber
        : -1;
}

std::string MakeIndexedEventKey(const char* eventName, int checkNumber) {
    if (eventName == nullptr || eventName[0] == '\0' || checkNumber <= 0) {
        return "";
    }

    return std::string(eventName) + ":" + std::to_string(checkNumber);
}

std::string MakeNamedEventKey(const char* eventName, const char* name) {
    if (eventName == nullptr || eventName[0] == '\0' || name == nullptr || name[0] == '\0') {
        return "";
    }

    return std::string(eventName) + ":" + name;
}

std::string NormalizeCupName(const char* cupName) {
    if (cupName == nullptr) {
        return "";
    }

    // Dreamcast cups use names such as "dc/silver" for the same cup.
    if (std::strncmp(cupName, "dc/", 3) == 0) {
        cupName += 3;
    }
    return cupName;
}

std::string MakeCupStagePlaceEventKey(const std::string& cupName, int stageNumber, int place) {
    // Bronze, stage 1, and a place of 3 produce
    // "cup_stage_place:bronze:stage_1:top_3" for third place or better.
    std::string eventKey = MakeNamedEventKey(CupStagePlace, cupName.c_str());
    return eventKey + ":stage_" + std::to_string(stageNumber) + ":top_" + std::to_string(place);
}

std::optional<CupStagePlacement> ParseCupStagePlaceEventKey(const std::string& eventKey) {
    // Match the whole key and capture the cup name, stage number, and placement.
    // Pattern: "cup_stage_place:<cup_name>:stage_<stage_number>:top_<place>"
    static const std::regex pattern(std::string(CupStagePlace) + R"(:(.+):stage_([0-9]+):top_([0-9]+))");
    std::smatch match;
    if (!std::regex_match(eventKey, match, pattern)) {
        return std::nullopt;
    }

    try {
        const std::string cupName = match[1].str();
        const int stageNumber = std::stoi(match[2].str());
        const int place = std::stoi(match[3].str());
        if (stageNumber == 0 || place == 0) {
            return std::nullopt;
        }
        return CupStagePlacement{cupName, stageNumber, place};
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

} // namespace ArchipelagoEventKeys
} // namespace Randomizer
