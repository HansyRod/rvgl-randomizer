#include "ProgressFlagHooks.h"
#include "ArchipelagoClient.h"
#include "ArchipelagoEventKeys.h"
#include "Carsanity.h"
#include "CupStagePlacements.h"
#include "Addresses.h"
#include "KnockoutMode.h"
#include "Logger.h"
#include "MenuMod.h"
#include "RandomizerState.h"
#include "RVGLMemory.h"
#include "ThirtyCarCupMod.h"
#include "TrackHooks.h"
#include <array>
#include <cstdint>

namespace {

constexpr int kStockProgressTrackCount = 14;
constexpr int kGameModeCurrentTrackOffset = 0x08;

enum class ProgressEventKind {
    TimeTrialChallengeBeaten,
    PracticeStarFound,
    SingleRaceWon,
    KnockoutRaceWon,
    ChampionshipWon,
    CupStageFinished,
    StuntArenaStarCaught
};

const char* GetProgressEventName(ProgressEventKind kind) {
    switch (kind) {
    case ProgressEventKind::TimeTrialChallengeBeaten:
        return "TimeTrialChallengeBeaten";
    case ProgressEventKind::PracticeStarFound:
        return "PracticeStarFound";
    case ProgressEventKind::SingleRaceWon:
        return "SingleRaceWon";
    case ProgressEventKind::KnockoutRaceWon:
        return "KnockoutRaceWon";
    case ProgressEventKind::ChampionshipWon:
        return "ChampionshipWon";
    case ProgressEventKind::CupStageFinished:
        return "CupStageFinished";
    case ProgressEventKind::StuntArenaStarCaught:
        return "StuntArenaStarCaught";
    default:
        return "Unknown";
    }
}

const char* GetTimeTrialEventKeyName(uint32_t flag) {
    using namespace Randomizer::ArchipelagoEventKeys;

    switch (flag) {
    case TRACKPROGRESS_NORMAL_CHALLENGE_BEATEN:
        return TimeTrialNormal;
    case TRACKPROGRESS_REVERSE_CHALLENGE_BEATEN:
        return TimeTrialReverse;
    case TRACKPROGRESS_MIRROR_CHALLENGE_BEATEN:
        return TimeTrialMirror;
    default:
        return nullptr;
    }
}

const char* GetTrackEventKeyName(ProgressEventKind kind, uint32_t flag) {
    using namespace Randomizer::ArchipelagoEventKeys;

    switch (kind) {
    case ProgressEventKind::TimeTrialChallengeBeaten:
        return GetTimeTrialEventKeyName(flag);
    case ProgressEventKind::PracticeStarFound:
        return PracticeStar;
    case ProgressEventKind::SingleRaceWon:
        return SingleRaceWin;
    default:
        return nullptr;
    }
}

int GetCurrentGameModeValue() {
    return *reinterpret_cast<int*>(AbsFromRva(RVA_GAME_MODE));
}

int GetCurrentTrackIndex() {
    return *reinterpret_cast<int*>(AbsFromRva(RVA_GAME_MODE) + kGameModeCurrentTrackOffset);
}

uint32_t GetTrackProgressFlags(int trackIndex) {
    TrackInfo* track = Randomizer::GetTrackInfoByRuntimeIndex(trackIndex);
    if (track == nullptr) {
        return 0;
    }

    return static_cast<uint32_t>(track->trackProgressFlags);
}

void EmitTrackProgressEvent(ProgressEventKind kind, int trackIndex, uint32_t flag) {
    TrackInfo* track = Randomizer::GetTrackInfoByRuntimeIndex(trackIndex);
    const char* folderName = track != nullptr ? track->folderName : "<unknown>";
    const char* eventKeyName = GetTrackEventKeyName(kind, flag);
    const std::string eventKey =
        track != nullptr
            ? Randomizer::ArchipelagoEventKeys::MakeNamedEventKey(eventKeyName, track->folderName)
            : "";

    Logger::TimestampLogf(
        "[ProgressFlagHooks] %s track=%d folder='%s' flag=0x%08x apKey='%s'",
        GetProgressEventName(kind),
        trackIndex,
        folderName,
        flag,
        eventKey.empty() ? "<none>" : eventKey.c_str()
    );

    Randomizer::QueueArchipelagoEventKey(eventKey);
}

void EmitChampionshipWonEvent(int difficultyTier) {
    const std::string eventKey = Randomizer::ArchipelagoEventKeys::MakeIndexedEventKey(
        Randomizer::ArchipelagoEventKeys::ChampionshipWin,
        difficultyTier
    );

    Logger::TimestampLogf(
        "[ProgressFlagHooks] %s difficultyTier=%d apKey='%s'",
        GetProgressEventName(ProgressEventKind::ChampionshipWon),
        difficultyTier,
        eventKey.empty() ? "<none>" : eventKey.c_str()
    );

    Randomizer::QueueArchipelagoEventKey(eventKey);
}

void EmitCupStageFinishedEvent(const char* cupName, int stageNumber, int finishPlace) {
    Logger::TimestampLogf(
        "[ProgressFlagHooks] %s cup=%s stage=%d place=%d",
        GetProgressEventName(ProgressEventKind::CupStageFinished),
        cupName,
        stageNumber,
        finishPlace
    );

    Randomizer::HandleArchipelagoCupStagePlacement(cupName, stageNumber, finishPlace);
}

void EmitStuntArenaStarCaughtEvent(int starId) {
    const int checkNumber = Randomizer::ArchipelagoEventKeys::GetStuntStarCheckNumber(starId);
    const std::string eventKey = Randomizer::ArchipelagoEventKeys::MakeIndexedEventKey(
        Randomizer::ArchipelagoEventKeys::StuntStar,
        checkNumber
    );

    Logger::TimestampLogf(
        "[ProgressFlagHooks] %s starId=%d apKey='%s'",
        GetProgressEventName(ProgressEventKind::StuntArenaStarCaught),
        starId,
        eventKey.empty() ? "<none>" : eventKey.c_str()
    );

    Randomizer::QueueArchipelagoEventKey(eventKey);
}

void EmitNewTrackFlagEvents(
    int trackIndex,
    uint32_t beforeFlags,
    uint32_t afterFlags,
    uint32_t watchedFlags,
    ProgressEventKind kind
) {
    const uint32_t newFlags = (~beforeFlags) & afterFlags & watchedFlags;
    if (newFlags == 0) {
        return;
    }

    for (uint32_t flag = 1; flag != 0; flag <<= 1) {
        if ((newFlags & flag) != 0) {
            EmitTrackProgressEvent(kind, trackIndex, flag);
        }
    }
}

} // anonymous namespace

namespace Randomizer {

FnUpdateTimeTrialLeaderboards Orig_UpdateTimeTrialLeaderboards = nullptr;
FnPickup_CollectProgressObject Orig_Pickup_CollectProgressObject = nullptr;
FnEngine_UpdateRaceProgress Orig_Engine_UpdateRaceProgress = nullptr;
FnCup_OnStageFinished Orig_Cup_OnStageFinished = nullptr;
FnRace_TeardownAndSave Orig_Race_TeardownAndSave = nullptr;

void Hook_Race_TeardownAndSave() {
    const RaceTransitionRequest* transitionRequest = GetRaceTransitionRequest();
    // A track change may call teardown again after the race is already gone.
    // Capture this before the original clears the live car and level state.
    const bool restartingRace = GetGameModeRuntime().levelState == 2 && // Initialized race; teardown changes this to 1.
        transitionRequest != nullptr &&
        *transitionRequest == RaceTransitionRequest::ReloadRace && // Restart/reload requested by Restart Race, Next Car or Next Track.
        !IsReplayPlayback() && GetGameModeRuntime().mode != MODE_REPLAY;
    Orig_Race_TeardownAndSave();
    if (restartingRace) {
        ApplyPendingInRaceCarSelection();
    }
}

void Hook_UpdateTimeTrialLeaderboards(int* carRaceData) {
    const int trackIndex = GetCurrentTrackIndex();
    const uint32_t beforeFlags = GetTrackProgressFlags(trackIndex);

    Orig_UpdateTimeTrialLeaderboards(carRaceData);

    const uint32_t afterFlags = GetTrackProgressFlags(trackIndex);
    constexpr uint32_t watchedFlags =
        TRACKPROGRESS_NORMAL_CHALLENGE_BEATEN |
        TRACKPROGRESS_REVERSE_CHALLENGE_BEATEN |
        TRACKPROGRESS_MIRROR_CHALLENGE_BEATEN;

    EmitNewTrackFlagEvents(
        trackIndex,
        beforeFlags,
        afterFlags,
        watchedFlags,
        ProgressEventKind::TimeTrialChallengeBeaten
    );
}

void Hook_Pickup_CollectProgressObject(void* pickup) {
    const int gameMode = GetCurrentGameModeValue();
    const int trackIndex = GetCurrentTrackIndex();
    const uint32_t beforeFlags = GetTrackProgressFlags(trackIndex);

    StuntArenaProgressRuntime* progressCache = GetStuntArenaProgress();
    const int beforeStuntCount =
        gameMode == MODE_STUNT_ARENA && progressCache != nullptr
            ? progressCache->caughtCount
            : -1;

    Orig_Pickup_CollectProgressObject(pickup);

    if (gameMode == MODE_PRACTICE) {
        const uint32_t afterFlags = GetTrackProgressFlags(trackIndex);
        EmitNewTrackFlagEvents(
            trackIndex,
            beforeFlags,
            afterFlags,
            TRACKPROGRESS_PRACTICE_STAR,
            ProgressEventKind::PracticeStarFound
        );
        return;
    }

    if (gameMode != MODE_STUNT_ARENA || progressCache == nullptr || beforeStuntCount < 0) {
        return;
    }

    const int afterStuntCount =
        progressCache->caughtCount;
    if (afterStuntCount <= beforeStuntCount) {
        return;
    }

    const int maxStuntCount =
        progressCache->totalCount;
    const int safeAfterStuntCount =
        maxStuntCount > 0 && afterStuntCount > maxStuntCount
            ? maxStuntCount
            : afterStuntCount;

    for (int starIndex = beforeStuntCount; starIndex < safeAfterStuntCount; ++starIndex) {
        const int starId = progressCache->caughtStarIds[starIndex];
        EmitStuntArenaStarCaughtEvent(starId);
    }
}

void Hook_Engine_UpdateRaceProgress() {
    RandomizerContext& ctx = GetRandomizerContext();
    const int trackIndex = GetCurrentTrackIndex();
    const uint32_t beforeFlags = GetTrackProgressFlags(trackIndex);
    const bool knockoutRace =
        IsKnockoutModeEnabled() &&
        ctx.knockoutState.modeActive &&
        GetGameModeRuntime().mode == MODE_SINGLE_RACE;
    const bool knockoutRaceWasActive = knockoutRace && ctx.knockoutState.raceActive;

    Orig_Engine_UpdateRaceProgress();

    TrackInfo* track = GetTrackInfoByRuntimeIndex(trackIndex);
    if (knockoutRace && track != nullptr && (beforeFlags & TRACKPROGRESS_RACE_WON) == 0) {
        // Native Engine_UpdateRaceProgress treats Knockout as Single Race and
        // sets the normal race-win bit when the player crosses the finish line.
        // Preserve pre-existing Single Race progress, but discard a new native
        // flag so Knockout wins remain a separate progress event.
        track->trackProgressFlags = static_cast<TrackProgressFlags>(
            track->trackProgressFlags & ~TRACKPROGRESS_RACE_WON
        );
    }

    UpdateKnockoutRaceProgress();

    const uint32_t afterFlags = GetTrackProgressFlags(trackIndex);
    if (knockoutRace) {
        if (knockoutRaceWasActive && !ctx.knockoutState.raceActive && ctx.knockoutState.playerWon &&
            track != nullptr) {
            const uint32_t flagsBeforeKnockoutWin =
                static_cast<uint32_t>(track->trackProgressFlags);
            track->trackProgressFlags = static_cast<TrackProgressFlags>(
                flagsBeforeKnockoutWin | TRACKPROGRESS_KNOCKOUT_WON
            );

            EmitNewTrackFlagEvents(
                trackIndex,
                flagsBeforeKnockoutWin,
                static_cast<uint32_t>(track->trackProgressFlags),
                TRACKPROGRESS_KNOCKOUT_WON,
                ProgressEventKind::KnockoutRaceWon
            );
        }
        return;
    }

    UpdateCarsanityRaceProgress();

    EmitNewTrackFlagEvents(
        trackIndex,
        beforeFlags,
        afterFlags,
        TRACKPROGRESS_RACE_WON,
        ProgressEventKind::SingleRaceWon
    );
}

void UpdateCupStagePlacementProgress(CupPostRaceState previousState) {
    // RVGL enters AwaitingReady after finalizing the race results, before advancing the cup stage.
    // Skip replay playback and frames outside that one-time transition.
    if (previousState != CupPostRaceState::Initial || GetCupPostRaceState() != CupPostRaceState::AwaitingReady ||
        IsReplayPlayback()) {
        return;
    }

    const CupProfile* cup = GetActiveCupRef();
    const int stage = GetCurrentCupStageIndex();
    const CarEntityRuntime* player = GetLocalPlayerCar();
    const RaceResultEntry* results = GetRaceResultTable();
    // Skip missing race data, invalid stage indices, and players without a recorded finish time.
    if (cup == nullptr || stage < 0 || stage >= cup->numStages || player == nullptr || results == nullptr ||
        player->finishTimeMs <= 0) {
        return;
    }

    const int position = player->finishPosition;
    // Skip unplaced players and positions outside the cup roster or result table.
    if (position < 0 || position >= cup->numCars || position >= randomizerMaxCarCount) {
        return;
    }
    const RaceResultEntry& result = results[position];
    // Skip DNFs and result entries that belong to a different car or finish time.
    if (result.car != player || result.dnfFlag != 0 || result.totalTimeMs != static_cast<uint32_t>(player->finishTimeMs)) {
        return;
    }

    EmitCupStageFinishedEvent(cup->internalName, stage + 1, position + 1);
}

void Hook_Cup_OnStageFinished() {
    std::array<uint32_t, kStockProgressTrackCount> beforeFlags = {};

    for (int trackIndex = 0; trackIndex < kStockProgressTrackCount; ++trackIndex) {
        beforeFlags[trackIndex] = GetTrackProgressFlags(trackIndex);
    }

    if (!HandleThirtyCarCupOnStageFinished()) {
        Orig_Cup_OnStageFinished();
    }

    std::array<bool, 6> emittedTiers = {};
    for (int trackIndex = 0; trackIndex < kStockProgressTrackCount; ++trackIndex) {
        TrackInfo* track = GetTrackInfoByRuntimeIndex(trackIndex);
        if (track == nullptr) {
            continue;
        }

        const uint32_t afterFlags = static_cast<uint32_t>(track->trackProgressFlags);
        const bool championshipFlagWasSet =
            (beforeFlags[trackIndex] & TRACKPROGRESS_COMPLETED) == 0 &&
            (afterFlags & TRACKPROGRESS_COMPLETED) != 0;

        if (!championshipFlagWasSet) {
            continue;
        }

        const int difficultyTier = track->difficultyRating;
        if (difficultyTier < 0 || difficultyTier >= static_cast<int>(emittedTiers.size())) {
            EmitChampionshipWonEvent(difficultyTier);
            continue;
        }

        if (!emittedTiers[difficultyTier]) {
            emittedTiers[difficultyTier] = true;
            EmitChampionshipWonEvent(difficultyTier);
        }
    }
}

} // namespace Randomizer
