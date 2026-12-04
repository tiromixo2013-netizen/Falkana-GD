#pragma once

#include <string_view>

namespace falkana::gameplay {

// Sprite-frame names confirmed against the original 2.2081 GJ_GameSheet
// and GJ_GameSheet02 atlases. This catalog is a render lookup only; it does
// not classify collision, trigger, or gameplay behavior.
class GdObjectSpriteCatalog final {
public:
    static std::string_view frameForObjectId(int objectId) noexcept;
};

} // namespace falkana::gameplay
