#include "ObjectSectionIndex.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace falkana::gameplay {

ObjectSectionIndex::ObjectSectionIndex(double sectionWidth) noexcept
    : sectionWidth_(sectionWidth) {}

bool ObjectSectionIndex::valid() const noexcept {
    return std::isfinite(sectionWidth_) && sectionWidth_ > 0.0;
}

std::size_t ObjectSectionIndex::sectionForX(double x) const noexcept {
    if (!valid() || !std::isfinite(x) || x <= 0.0)
        return 0;
    const double section = std::floor(x / sectionWidth_);
    if (section >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
        return std::numeric_limits<std::size_t>::max();
    return static_cast<std::size_t>(section);
}

void ObjectSectionIndex::build(std::span<const double> objectXPositions) {
    sections_.clear();
    objectCount_ = objectXPositions.size();
    if (!valid() || objectXPositions.empty())
        return;

    std::size_t maxSection = 0;
    for (double x : objectXPositions) {
        if (!std::isfinite(x))
            continue;
        const auto section = sectionForX(x);
        if (section > maxSection)
            maxSection = section;
    }

    // Refuse pathological sparse coordinates instead of allocating an enormous
    // empty vector. Callers can fall back to a sorted/alternative index.
    if (maxSection > objectXPositions.size() * 1024ULL + 1024ULL) {
        objectCount_ = 0;
        return;
    }

    sections_.resize(maxSection + 1);
    for (std::size_t i = 0; i < objectXPositions.size(); ++i) {
        if (!std::isfinite(objectXPositions[i]))
            continue;
        sections_[sectionForX(objectXPositions[i])].push_back(i);
    }
}

std::span<const std::size_t> ObjectSectionIndex::objectsInSection(
    std::size_t section) const noexcept {
    if (section >= sections_.size())
        return {};
    return sections_[section];
}

void ObjectSectionIndex::appendObjectsInSections(
    std::size_t firstSection, std::size_t endSection,
    std::vector<std::size_t>& output) const {
    const auto first = std::min(firstSection, sections_.size());
    const auto end = std::min(std::max(first, endSection), sections_.size());
    const auto outputStart = output.size();
    for (std::size_t section = first; section < end; ++section) {
        const auto indices = objectsInSection(section);
        output.insert(output.end(), indices.begin(), indices.end());
    }
    std::sort(output.begin() + static_cast<std::ptrdiff_t>(outputStart), output.end());
}

std::size_t ObjectSectionIndex::sectionCount() const noexcept {
    return sections_.size();
}

std::size_t ObjectSectionIndex::objectCount() const noexcept {
    return objectCount_;
}

} // namespace falkana::gameplay
