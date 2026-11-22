#include "CustomUnlocks.h"
#include "RVGLAddresses.h"
#include "RandomizerState.h"
#include "TrackHooks.h"
#include "CarHooks.h"
#include "CupHooks.h"
#include "Logger.h"
#include "ProgressTableHooks.h"

namespace Randomizer {

bool HasRequiredTracks(const CustomUnlockCondition* condition, bool (*hasTrackProgress)(int trackIndex)) {
    if (condition == nullptr || condition->trackFolders.empty()) {
        return false;
    }

    for (const std::string& trackFolder : condition->trackFolders) {
        if (trackFolder.empty()) {
            return false;
        }

        const int trackIndex = FindTrackIdByFolderName(trackFolder);
        if (trackIndex < 0 || !hasTrackProgress(trackIndex)) {
            return false;
        }
    }

    return true;
}

bool HasRequiredCount(const CustomUnlockCondition* condition, int currentCount) {
    return condition != nullptr && condition->requiredCount > 0 && currentCount >= condition->requiredCount;
}

bool HasTrackProgressFlag(int trackIndex, TrackProgressFlags flag) {
    EnsureProgressLoaded(trackIndex);
    TrackInfo* track = GetTrackInfoByRuntimeIndex(trackIndex);
    return track != nullptr && (track->trackProgressFlags & flag) != 0;
}

int CountTracksWithProgressFlag(TrackProgressFlags flag) {
    const int trackCount = GetRuntimeTrackCount();
    int count = 0;

    for (int trackIndex = 0; trackIndex < trackCount; ++trackIndex) {
        if (HasTrackProgressFlag(trackIndex, flag)) {
            ++count;
        }
    }

    return count;
}

bool IsDefaultObtain(int32_t obtain) {
    return obtain >= -1 && obtain <= 5;
}

bool IsCustomObtain(int32_t obtain) {
    return obtain > 5;
}

bool HasRaceWin(int trackIndex) {
    return HasTrackProgressFlag(trackIndex, TRACKPROGRESS_RACE_WON);
}

bool HasPracticeStar(int trackIndex) {
    return HasTrackProgressFlag(trackIndex, TRACKPROGRESS_PRACTICE_STAR);
}

bool HasNormalTimeTrialBeaten(int trackIndex) {
    return HasTrackProgressFlag(trackIndex, TRACKPROGRESS_NORMAL_CHALLENGE_BEATEN);
}

int CountRaceWins() {
    return CountTracksWithProgressFlag(TRACKPROGRESS_RACE_WON);
}

int CountPracticeStars() {
    return CountTracksWithProgressFlag(TRACKPROGRESS_PRACTICE_STAR);
}

int CountNormalTimeTrialsBeaten() {
    return CountTracksWithProgressFlag(TRACKPROGRESS_NORMAL_CHALLENGE_BEATEN);
}

int GetStuntArenaStarsFound() {
    return *reinterpret_cast<int*>(AbsFromRva(RVA_TOTAL_STARS_EARNED));
}

void MarkArchipelagoItemReceived(const std::string& itemName) {
    if (itemName.empty()) {
        return;
    }

    ArchipelagoRuntimeState& archipelagoState = GetRandomizerContext().archipelagoState;
    std::lock_guard<std::mutex> lock(archipelagoState.itemMutex);
    // insert() returns {iterator, inserted}; second indicates whether ownership is new.
    const auto insertionResult = archipelagoState.receivedItems.insert(itemName);
    const bool isNewUnlock = insertionResult.second;
    if (isNewUnlock) {
        // RVGL availability needs reevaluation when a new unlock is received.
        archipelagoState.unlockRefreshPending = true;
    }
}

bool HasArchipelagoItem(const std::string& itemName) {
    if (itemName.empty()) {
        return false;
    }

    ArchipelagoRuntimeState& archipelagoState = GetRandomizerContext().archipelagoState;
    std::lock_guard<std::mutex> lock(archipelagoState.itemMutex);
    return archipelagoState.receivedItems.find(itemName) != archipelagoState.receivedItems.end();
}

void ClearArchipelagoItems() {
    ArchipelagoRuntimeState& archipelagoState = GetRandomizerContext().archipelagoState;
    std::lock_guard<std::mutex> lock(archipelagoState.itemMutex);
    if (!archipelagoState.receivedItems.empty()) {
        archipelagoState.unlockRefreshPending = true;
    }
    archipelagoState.receivedItems.clear();
}

void RefreshArchipelagoUnlocks() {
    ArchipelagoRuntimeState& archipelagoState = GetRandomizerContext().archipelagoState;
    {
        std::lock_guard<std::mutex> lock(archipelagoState.itemMutex);
        if (!archipelagoState.unlockRefreshPending) {
            return;
        }
        archipelagoState.unlockRefreshPending = false;
    }

    ConfigData* config = GetActiveConfig();
    if (config == nullptr || !config->archipelago.has_value()) {
        return;
    }

    UpdateCarCustomUnlocks();

    const Obtain archipelagoObtain = static_cast<Obtain>(CustomUnlockMethod::ArchipelagoItem);
    for (int trackIndex = 0; trackIndex < GetRuntimeTrackCount(); ++trackIndex) {
        TrackInfo* track = GetTrackInfoByRuntimeIndex(trackIndex);
        if (track != nullptr && track->obtainCondition == archipelagoObtain) {
            // A full server inventory may remove a cached unlock. Rebuild mode
            // availability while preserving the flag that says the track exists.
            constexpr uint32_t selectableModes =
                TRACKAVAIL_NORMAL | TRACKAVAIL_MIRROR | TRACKAVAIL_REVERSE | TRACKAVAIL_REVERSE_MIRROR;
            track->trackAvailFlags = static_cast<TrackAvailFlags>(track->trackAvailFlags & ~selectableModes);
            Hook_Track_ApplyCustomUnlock(trackIndex);
        }
    }

    for (int cupID = 1; cupID <= static_cast<int>(config->cups.size()); ++cupID) {
        CupProfile* cup = GetCupProfileByCupID(cupID);
        if (cup != nullptr && cup->numStages > 0 &&
            cup->obtainCondition == archipelagoObtain) {
            Hook_Cup_ValidateAndCheckUnlock(cupID);
        }
    }
}

bool EvaluateCustomUnlock(
    UnlockTargetKind targetKind,
    int targetIndex,
    int32_t obtain,
    const CustomUnlockCondition* condition
) {
    (void)targetKind;
    (void)targetIndex;

    switch (static_cast<CustomUnlockMethod>(obtain)) {
    case CustomUnlockMethod::SpecificRaceWin:
        return HasRequiredTracks(condition, HasRaceWin);
    case CustomUnlockMethod::SpecificPracticeStar:
        return HasRequiredTracks(condition, HasPracticeStar);
    case CustomUnlockMethod::SpecificTimeTrial:
        return HasRequiredTracks(condition, HasNormalTimeTrialBeaten);
    case CustomUnlockMethod::RaceWinCount:
        return HasRequiredCount(condition, CountRaceWins());
    case CustomUnlockMethod::PracticeStarCount:
        return HasRequiredCount(condition, CountPracticeStars());
    case CustomUnlockMethod::TimeTrialCount:
        return HasRequiredCount(condition, CountNormalTimeTrialsBeaten());
    case CustomUnlockMethod::StuntArenaStarCount:
        return HasRequiredCount(condition, GetStuntArenaStarsFound());
    case CustomUnlockMethod::ArchipelagoItem:
        return condition != nullptr && HasArchipelagoItem(condition->archipelagoItem);
    default:
        return false;
    }
}

const CustomUnlockCondition* GetCarCustomUnlockCondition(int carIndex) {
    RandomizedCar* carConfig = GetCarConfigByRuntimeIndex(carIndex);
    if (carConfig == nullptr || !carConfig->customUnlock.has_value()) {
        return nullptr;
    }

    return &carConfig->customUnlock.value();
}

bool ShouldBypassCustomCarUnlocks() {
    const int unlockChecksEnabled = *reinterpret_cast<int*>(AbsFromRva(RVA_UNLOCK_CHECKS_ENABLED));
    const bool forceUnlockAll = *reinterpret_cast<bool*>(AbsFromRva(RVA_FORCE_UNLOCK_ALL_CARS));
    return unlockChecksEnabled == 0 || forceUnlockAll;
}

void TriggerNativeCarUnlockDialog() {
    *reinterpret_cast<int*>(AbsFromRva(RVA_TIER_UNLOCK_TRIGGER)) = 0;
}

void LogMissingCustomCarUnlockOnce(int carIndex, const CarInfo& car) {
    static std::unordered_set<int> loggedCarIndices;
    if (!loggedCarIndices.insert(carIndex).second) {
        return;
    }

    Logger::TimestampLogf(
        "[UpdateCarSelectability] Warning: Custom unlock obtain %d for car %d ('%s') has no customUnlock config.",
        static_cast<int>(car.obtainCondition),
        carIndex,
        car.internalName
    );
}

void UpdateCarCustomUnlocks() {

    CarInfo* rawPool = GetCarPool();
    int carCount = GetRuntimeCarCount();
    CarRuntimeState& carState = GetRandomizerContext().carState;

    if (rawPool == nullptr || carCount <= 0 || ShouldBypassCustomCarUnlocks()) {
        return;
    }

    if (carState.carSelectableState.size() < static_cast<size_t>(carCount)) {
        carState.carSelectableState.resize(carCount, false);
    }

    for (int i = 0; i < carCount; ++i) {
        CarInfo& currentCar = rawPool[i];
        const int32_t obtain = static_cast<int32_t>(currentCar.obtainCondition);

        if (!IsCustomObtain(obtain)) {
            continue;
        }

        const CustomUnlockCondition* customUnlock = GetCarCustomUnlockCondition(i);
        if (customUnlock == nullptr) {
            currentCar.selectableByPlayer = false;
            carState.carSelectableState[i] = false;
            LogMissingCustomCarUnlockOnce(i, currentCar);
            continue;
        }

        const bool isUnlocked = EvaluateCustomUnlock(
            UnlockTargetKind::Car,
            i,
            obtain,
            customUnlock
        );
        currentCar.selectableByPlayer = isUnlocked;

        if (carState.checkCarUnlocksPopup &&
            isUnlocked &&
            !carState.carSelectableState[i]) {
            TriggerNativeCarUnlockDialog();
        }

        // Keep the transition cache independent from CarInfo::selectableByPlayer.
        // Native car/physics synchronization can temporarily overwrite that
        // field with false for custom obtain values because RVGL does not know
        // how to evaluate obtain values above 5.
        carState.carSelectableState[i] = isUnlocked;
    }

    carState.checkCarUnlocksPopup = true;
}

} // namespace Randomizer
