#include "LevelSectionWindow.h"
#include "ObjectSectionIndex.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace falkana::gameplay {
namespace {
std::size_t clampFloor(double x, double width, std::size_t count) noexcept {
    if (count == 0 || !std::isfinite(x) || x <= 0.0)
        return 0;
    const double section = std::floor(x / width);
    if (section >= static_cast<double>(count))
        return count;
    return static_cast<std::size_t>(section);
}

std::size_t clampCeil(double x, double width, std::size_t count) noexcept {
    if (count == 0 || !std::isfinite(x) || x <= 0.0)
        return 0;
    const double section = std::ceil(x / width);
    if (section >= static_cast<double>(count))
        return count;
    return static_cast<std::size_t>(section);
}

SectionRange makeRange(double left, double right, double width,
                       std::size_t count, std::size_t padding) noexcept {
    if (count == 0 || !std::isfinite(left) || !std::isfinite(right) ||
        right < left || !std::isfinite(width) || width <= 0.0)
        return {};

    const auto firstBase = clampFloor(left, width, count);
    const auto endBase = clampCeil(right, width, count);
    const auto first = firstBase > padding ? firstBase - padding : 0;
    const auto end = std::min(count, endBase > count - std::min(count, padding)
                                      ? count : endBase + padding);
    return {first, std::max(first, end)};
}
}

LevelSectionWindowPlan LevelSectionWindow::build(
    double cameraLeft, double cameraRight, double playerX, double sectionWidth,
    std::size_t sectionCount, std::size_t renderPaddingSections,
    double collisionBehind, double collisionAhead) noexcept {
    LevelSectionWindowPlan plan;
    if (!std::isfinite(cameraLeft) || !std::isfinite(cameraRight) ||
        !std::isfinite(playerX) || !std::isfinite(sectionWidth) ||
        !std::isfinite(collisionBehind) || !std::isfinite(collisionAhead) ||
        sectionWidth <= 0.0 || cameraRight < cameraLeft ||
        collisionBehind < 0.0 || collisionAhead < 0.0)
        return plan;

    plan.render = makeRange(cameraLeft, cameraRight, sectionWidth,
                            sectionCount, renderPaddingSections);
    plan.collision = makeRange(playerX - collisionBehind,
                               playerX + collisionAhead,
                               sectionWidth, sectionCount, 0);
    plan.valid = true;
    return plan;
}

bool LevelSectionWindow::appendRenderCandidates(
    const LevelSectionWindowPlan& plan, const ObjectSectionIndex& index,
    std::vector<std::size_t>& output) {
    if (!plan.valid || !index.valid() || plan.render.empty() ||
        plan.render.first >= index.sectionCount())
        return plan.valid && index.valid() && plan.render.empty();
    index.appendObjectsInSections(plan.render.first, plan.render.end, output);
    return true;
}

bool LevelSectionWindow::appendCollisionCandidates(
    const LevelSectionWindowPlan& plan, const ObjectSectionIndex& index,
    std::vector<std::size_t>& output) {
    if (!plan.valid || !index.valid() || plan.collision.empty() ||
        plan.collision.first >= index.sectionCount())
        return plan.valid && index.valid() && plan.collision.empty();
    index.appendObjectsInSections(plan.collision.first, plan.collision.end, output);
    return true;
}

} // namespace falkana::gameplay
