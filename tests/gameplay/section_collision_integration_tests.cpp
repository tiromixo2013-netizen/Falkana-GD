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
    // Global CollisionBlock candidates are independent of section buckets and keep insertion order.\n    GameObjectSectionIndex globalSections;\n    assert(globalSections.add({40, cell, true, false, true}));\n    assert(globalSections.add({15, cell, true, false, true}));\n    std::vector<CollisionCandidate> globalCandidates;\n    globalCandidates.push_back(makeCandidate(15, {{0, 0}, {5, 5}}));\n    globalCandidates.push_back(makeCandidate(40, {{0, 0}, {5, 5}}));\n    auto globalHits = CollisionCandidatePipeline::collectGlobalSecondary(\n        query, globalSections, SecondarySectionFamily::CollisionBlock, globalCandidates, {});\n    assert(globalHits.size() == 2);\n    assert(globalHits[0]->sectionObjectId == 40 && globalHits[1]->sectionObjectId == 15);\n    return 0;
}
