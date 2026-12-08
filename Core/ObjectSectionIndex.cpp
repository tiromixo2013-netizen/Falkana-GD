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
    sectionOffsets_.clear();
    objectIndices_.clear();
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
    // empty offset table. Callers can fall back to a sorted/alternative index.
    if (maxSection > objectXPositions.size() * 1024ULL + 1024ULL) {
        objectCount_ = 0;
        return;
    }

    // CSR build:
    // 1) Count each section into its end-offset slot.
    // 2) Prefix-sum to obtain section ranges.
    // 3) Fill backwards while decrementing end offsets. Reverse traversal plus
    //    decrement preserves ascending source-object order inside each section.
    sectionOffsets_.assign(maxSection + 2, 0);
    for (double x : objectXPositions) {
        if (!std::isfinite(x))
            continue;
        ++sectionOffsets_[sectionForX(x) + 1];
    }
    for (std::size_t i = 1; i < sectionOffsets_.size(); ++i)
        sectionOffsets_[i] += sectionOffsets_[i - 1];

    objectIndices_.resize(sectionOffsets_.back());
    for (std::size_t i = objectXPositions.size(); i-- > 0;) {
        const double x = objectXPositions[i];
        if (!std::isfinite(x))
            continue;
        const auto section = sectionForX(x);
        const auto slot = --sectionOffsets_[section + 1];
        objectIndices_[slot] = i;
    }

    // Restore prefix offsets after using each section's end as a cursor.
    for (std::size_t i = 0; i + 1 < sectionOffsets_.size(); ++i)
        sectionOffsets_[i] = sectionOffsets_[i + 1];
    sectionOffsets_.back() = objectIndices_.size();
}

std::span<const std::size_t> ObjectSectionIndex::objectsInSection(
    std::size_t section) const noexcept {
    if (section >= sectionCount())
        return {};
    const auto first = sectionOffsets_[section];
    const auto end = sectionOffsets_[section + 1];
    if (first == end)
        return {};
    return std::span<const std::size_t>(objectIndices_.data() + first, end - first);
}

void ObjectSectionIndex::appendObjectsInSections(
    std::size_t firstSection, std::size_t endSection,
    std::vector<std::size_t>& output) const {
    const auto first = std::min(firstSection, sectionCount());
    const auto end = std::min(std::max(first, endSection), sectionCount());
    if (first == end)
        return;

    const auto outputStart = output.size();
    const auto firstIndex = sectionOffsets_[first];
    const auto endIndex = sectionOffsets_[end];
    if (firstIndex != endIndex) {
        output.insert(output.end(),
                      objectIndices_.begin() + static_cast<std::ptrdiff_t>(firstIndex),
                      objectIndices_.begin() + static_cast<std::ptrdiff_t>(endIndex));
        std::sort(output.begin() + static_cast<std::ptrdiff_t>(outputStart), output.end());
    }
}

std::size_t ObjectSectionIndex::sectionCount() const noexcept {
    return sectionOffsets_.empty() ? 0 : sectionOffsets_.size() - 1;
}

std::size_t ObjectSectionIndex::objectCount() const noexcept {
    return objectCount_;
}

std::size_t ObjectSectionIndex::estimatedStorageBytes() const noexcept {
    return sectionOffsets_.capacity() * sizeof(std::size_t) +
           objectIndices_.capacity() * sizeof(std::size_t);
}

} // namespace falkana::gameplay
