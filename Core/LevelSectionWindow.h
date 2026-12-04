#pragma once

#include <cstddef>

namespace falkana::gameplay {

struct SectionRange {
    std::size_t first{0};
    std::size_t end{0}; // half-open [first, end)

    bool empty() const noexcept { return first >= end; }
    std::size_t size() const noexcept { return empty() ? 0 : end - first; }
    bool contains(std::size_t section) const noexcept {
        return section >= first && section < end;
    }
};

struct LevelSectionWindowPlan {
    SectionRange render;
    SectionRange collision;
    bool valid{false};
};

// Computes independent render-streaming and collision-candidate windows.
// This only selects candidate sections; it never disables simulation for
// objects that can affect gameplay.
class LevelSectionWindow final {
public:
    static LevelSectionWindowPlan build(
        double cameraLeft, double cameraRight,
        double playerX, double sectionWidth,
        std::size_t sectionCount,
        std::size_t renderPaddingSections,
        double collisionBehind,
        double collisionAhead) noexcept;
};

} // namespace falkana::gameplay
