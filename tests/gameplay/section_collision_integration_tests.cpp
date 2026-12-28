#include "falkana/gameplay/collision_pipeline.hpp"
#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    GameObjectSectionIndex sections;
    const SectionCoordinate cell{4, 9};
    assert(sections.add({30, cell, false, false, false}));
    assert(sections.add({10, cell, false, false, false}));
    assert(sections.add({20, cell, false, false, false}));

    const auto makeCandidate = [](std::uint32_t id, Aabb bounds) {
        CollisionCandidate candidate{};
        candidate.body = CollisionBody{id, bounds, true, true};
        candidate.objectType = 8;
        candidate.sectionObjectId = id;
        return candidate;
    };

    std::vector<CollisionCandidate> candidates;
    candidates.push_back(makeCandidate(30, {{0, 0}, {5, 5}}));
    candidates.push_back(makeCandidate(10, {{0, 0}, {5, 5}}));
    candidates.push_back(makeCandidate(20, {{100, 100}, {110, 110}}));
    candidates.push_back(makeCandidate(99, {{0, 0}, {5, 5}}));

    CollisionQuery query{{{0, 0}, {5, 5}},
                         {{2.5f, 2.5f}, {2.5f, 2.5f}, 0}, false};
    auto hits = CollisionCandidatePipeline::collectSection(
        query, sections, cell, SecondarySectionFamily::NonEffect, candidates, {});
    assert(hits.size() == 2);
    assert(hits[0]->body.id == 10 && hits[1]->body.id == 30);

    // A physics/body key is not silently treated as a GameObject section ID.
    candidates[0].sectionObjectId.reset();
    candidates[1].sectionObjectId.reset();
    hits = CollisionCandidatePipeline::collectSection(
        query, sections, cell, SecondarySectionFamily::NonEffect, candidates, {});
    assert(hits.empty());

    candidates[0].sectionObjectId = 30;
    candidates[1].sectionObjectId = 10;
    assert(sections.remove(10));
    hits = CollisionCandidatePipeline::collectSection(
        query, sections, cell, SecondarySectionFamily::NonEffect, candidates, {});
    assert(hits.size() == 1 && hits[0]->body.id == 30);

    // Global collision-block candidates are a separate list and preserve insertion order.
    GameObjectSectionIndex globalSections;
    assert(globalSections.add({40, cell, true, false, true}));
    assert(globalSections.add({15, cell, true, false, true}));
    std::vector<CollisionCandidate> globalCandidates;
    globalCandidates.push_back(makeCandidate(15, {{0, 0}, {5, 5}}));
    globalCandidates.push_back(makeCandidate(40, {{0, 0}, {5, 5}}));
    // Collision-block collection must not silently re-sort a bucket during a query.
    // Its ordering is established by the explicit reset-level sort pass.
    GameObjectSectionIndex blockOrder;
    assert(blockOrder.add({30, cell, true, false, false}));
    assert(blockOrder.add({10, cell, true, false, false}));
    std::vector<CollisionCandidate> blockCandidates;
    blockCandidates.push_back(makeCandidate(30, {{0, 0}, {5, 5}}));
    blockCandidates.push_back(makeCandidate(10, {{0, 0}, {5, 5}}));
    auto blockHits = CollisionCandidatePipeline::collectSection(
        query, blockOrder, cell, SecondarySectionFamily::CollisionBlock, blockCandidates, {});
    assert(blockHits.size() == 2);
    assert(blockHits[0]->sectionObjectId == 30 && blockHits[1]->sectionObjectId == 10);

    auto globalHits = CollisionCandidatePipeline::collectGlobalSecondary(
        query, globalSections, SecondarySectionFamily::CollisionBlock, globalCandidates, {});
    assert(globalHits.size() == 2);
    assert(globalHits[0]->sectionObjectId == 40 && globalHits[1]->sectionObjectId == 15);
    return 0;
}
