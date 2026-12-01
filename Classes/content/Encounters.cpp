#include "Content.h"

const EncounterConfig& getNoiseEncounter() {
    static const EncounterConfig encounter{u8"请求噪声团", 24, {{{6, false}, {4, true}}}};
    return encounter;
}
