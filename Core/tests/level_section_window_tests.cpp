#include "LevelSectionWindow.h"
#include "ObjectSectionIndex.h"

#include <array>
#include <vector>

#include <cassert>
#include <limits>

using namespace falkana::gameplay;

int main() {
    const auto plan = LevelSectionWindow::build(
        250.0, 650.0, 410.0, 100.0, 12, 1, 180.0, 220.0);
    assert(plan.valid);
    assert(plan.render.first == 1 && plan.render.end == 8);
    assert(plan.collision.first == 2 && plan.collision.end == 7);

    constexpr std::array<double, 8> objectX{50, 260, 120, 680, 400, 610, 310, 900};
    ObjectSectionIndex objectIndex(100.0);
    objectIndex.build(objectX);
    std::vector<std::size_t> visible{999};
    assert(LevelSectionWindow::appendRenderCandidates(plan, objectIndex, visible));
    constexpr std::array<std::size_t, 7> expectedVisible{999, 1, 2, 3, 4, 5, 6};
    assert(visible.size() == expectedVisible.size());
    for (std::size_t i = 0; i < visible.size(); ++i)
        assert(visible[i] == expectedVisible[i]);

    std::vector<std::size_t> collisionCandidates{777};
    assert(LevelSectionWindow::appendCollisionCandidates(plan, objectIndex, collisionCandidates));
    constexpr std::array<std::size_t, 5> expectedCollision{777, 1, 3, 4, 5, 6};
    assert(collisionCandidates.size() == expectedCollision.size());
    for (std::size_t i = 0; i < collisionCandidates.size(); ++i)
        assert(collisionCandidates[i] == expectedCollision[i]);

    const auto nearStart = LevelSectionWindow::build(
        -80.0, 130.0, 20.0, 100.0, 5, 2, 100.0, 200.0);
    assert(nearStart.valid);
    assert(nearStart.render.first == 0 && nearStart.render.end == 4);
    assert(nearStart.collision.first == 0 && nearStart.collision.end == 3);
    std::vector<std::size_t> startCollision;
    assert(LevelSectionWindow::appendCollisionCandidates(nearStart, objectIndex, startCollision));
    constexpr std::array<std::size_t, 3> expectedStartCollision{0, 1, 2};
    assert(startCollision.size() == expectedStartCollision.size());
    for (std::size_t i = 0; i < startCollision.size(); ++i)
        assert(startCollision[i] == expectedStartCollision[i]);

    const auto beyondEnd = LevelSectionWindow::build(
        900.0, 1200.0, 1100.0, 100.0, 10, 1, 100.0, 100.0);
    assert(beyondEnd.valid);
    assert(beyondEnd.render.first == 8 && beyondEnd.render.end == 10);
    assert(beyondEnd.collision.first == 10 && beyondEnd.collision.end == 10);

    const auto empty = LevelSectionWindow::build(
        0.0, 100.0, 50.0, 100.0, 0, 1, 10.0, 10.0);
    assert(empty.valid && empty.render.empty() && empty.collision.empty());

    const auto invalid = LevelSectionWindow::build(
        0.0, 100.0, 50.0, 0.0, 10, 1, 10.0, 10.0);
    assert(!invalid.valid);

    const auto negativePadding = LevelSectionWindow::build(
        0.0, 100.0, 50.0, 100.0, 10, 1, -1.0, 10.0);
    assert(!negativePadding.valid);

    const auto huge = LevelSectionWindow::build(
        0.0, std::numeric_limits<double>::max(), 50.0, 100.0,
        10, 2, 10.0, 10.0);
    assert(huge.valid && huge.render.end == 10);
    return 0;
}
