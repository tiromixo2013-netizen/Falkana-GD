#include "LevelSectionWindow.h"

#include <cassert>
#include <limits>

using namespace falkana::gameplay;

int main() {
    const auto plan = LevelSectionWindow::build(
        250.0, 650.0, 410.0, 100.0, 12, 1, 180.0, 220.0);
    assert(plan.valid);
    assert(plan.render.first == 1 && plan.render.end == 8);
    assert(plan.collision.first == 2 && plan.collision.end == 7);

    const auto nearStart = LevelSectionWindow::build(
        -80.0, 130.0, 20.0, 100.0, 5, 2, 100.0, 200.0);
    assert(nearStart.valid);
    assert(nearStart.render.first == 0 && nearStart.render.end == 4);
    assert(nearStart.collision.first == 0 && nearStart.collision.end == 3);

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
