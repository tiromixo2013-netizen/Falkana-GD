#include "GdObjectSpriteCatalog.h"

namespace falkana::gameplay {

std::string_view GdObjectSpriteCatalog::frameForObjectId(int id) noexcept {
    switch (id) {
    case 1: return "square_01_001.png";
    case 2: return "square_02_001.png";
    case 3: return "square_03_001.png";
    case 4: return "square_04_001.png";
    case 5: return "square_05_001.png";
    case 6: return "square_06_001.png";
    case 7: return "square_07_001.png";
    case 8: return "spike_01_001.png";
    case 9: return "pit_01_001.png";
    case 12: return "portal_03_front_001.png";
    case 13: return "portal_04_front_001.png";
    case 15: return "rod_01_001.png";
    case 16: return "rod_02_001.png";
    case 17: return "rod_03_001.png";
    case 18: return "d_spikes_01_001.png";
    case 19: return "d_spikes_02_001.png";
    case 20: return "d_spikes_03_001.png";
    case 21: return "d_spikes_04_001.png";
    case 39: return "spike_02_001.png";
    case 40: return "plank_01_001.png";
    case 41: return "chain_01_001.png";
    case 54: return "d_ball_05_001.png";
    case 62: return "square_b_01_001.png";
    case 65: return "square_b_04_001.png";
    case 103: return "spike_03_001.png";
    case 142: return "secretCoin_01_001.png";
    default: return {};
    }
}

} // namespace falkana::gameplay
