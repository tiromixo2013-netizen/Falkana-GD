#pragma once

#include <cstddef>
#include <vector>

namespace falkana::gameplay {

class ObjectSectionIndex;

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

    // Appends renderable object indices for the camera window.
    static bool appendRenderCandidates(const LevelSectionWindowPlan& plan,
                                       const ObjectSectionIndex& index,
                                       std::vector<std::size_t>& output);

    // Appends gameplay candidates for the player collision window. This is
    // deliberately separate from render culling so off-screen hazards,
    // solids, and triggers inside the collision horizon remain discoverable.
    static bool appendCollisionCandidates(const LevelSectionWindowPlan& plan,
                                          const ObjectSectionIndex& index,
                                          std::vector<std::size_t>& output);
};

} // namespace falkana::gameplay
