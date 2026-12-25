#include "CupStagePlacements.h"
#include "ArchipelagoClient.h"
#include "ArchipelagoEventKeys.h"
#include "ProfileHooks.h"
#include "RandomizerState.h"
#include <vector>

namespace Randomizer {

void HandleArchipelagoCupStagePlacement(const char* cupName, int stageNumber, int finishPlace) {
    const ConfigData* config = GetActiveConfig();
    // Cup stage checks are active only in an Archipelago seed.
    if (config == nullptr || !config->archipelago.has_value()) {
        return;
    }

    const auto& archipelago = *config->archipelago;
    const auto& seed = config->metadata.seed;
    const std::string normalizedCupName = ArchipelagoEventKeys::NormalizeCupName(cupName);
    // A placement needs an identifiable stage and a positive finishing place.
    if (normalizedCupName.empty() || stageNumber < 1 || finishPlace < 1) {
        return;
    }

    // Compare with the saved best finish for this stage.
    // We only queue events for a better finish than the previous best.
    // Zero means the stage has no saved result.
    const int previousPlace = GetArchipelagoProfileCupStagePlacement(seed, archipelago.slotNumber,
        normalizedCupName, stageNumber);
    if (previousPlace > 0 && finishPlace >= previousPlace) {
        return;
    }

    // Save the new best finish for this stage.
    RecordArchipelagoProfileCupStagePlacement(seed, archipelago.slotNumber, normalizedCupName, stageNumber, finishPlace);
    
    // Queue events for all enabled thresholds reached by this finish
    // that the previous best did not reach.
    for (int place = 1; place <= randomizerMaxCarCount; ++place) {
        const std::string eventKey = ArchipelagoEventKeys::MakeCupStagePlaceEventKey(normalizedCupName, stageNumber, place);
        const auto location = archipelago.locations.find(eventKey);
        // The seed's location map determines which thresholds are enabled.
        if (location == archipelago.locations.end() || location->second <= 0) {
            continue;
        }
        
        // Collect thresholds reached by this finish that the previous best did not reach.
        if (place >= finishPlace && (previousPlace <= 0 || place < previousPlace)) {
            QueueArchipelagoEventKey(eventKey);
        }
    }
}

} // namespace Randomizer
