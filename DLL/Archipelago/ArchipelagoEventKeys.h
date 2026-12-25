#pragma once

#include <optional>
#include <string>

namespace Randomizer {

namespace ArchipelagoEventKeys {

constexpr const char* SingleRaceWin = "single_race_win";
constexpr const char* CarRaceWin = "car_race_win";
constexpr const char* PracticeStar = "practice_star";
constexpr const char* TimeTrialNormal = "time_trial_normal";
constexpr const char* TimeTrialReverse = "time_trial_reverse";
constexpr const char* TimeTrialMirror = "time_trial_mirror";
constexpr const char* ChampionshipWin = "championship_win";
constexpr const char* CupStagePlace = "cup_stage_place";
constexpr const char* StuntStar = "stunt_star";

int GetStuntStarCheckNumber(int starId);
std::string MakeIndexedEventKey(const char* eventName, int checkNumber);
std::string MakeNamedEventKey(const char* eventName, const char* name);
struct CupStagePlacement {
    std::string cupName;
    int stageNumber;
    int place;
};

std::string NormalizeCupName(const char* cupName);
std::string MakeCupStagePlaceEventKey(const std::string& cupName, int stageNumber, int place);
std::optional<CupStagePlacement> ParseCupStagePlaceEventKey(const std::string& eventKey);

} // namespace ArchipelagoEventKeys

} // namespace Randomizer
