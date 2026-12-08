#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace falkana::gameplay {

// X-axis spatial buckets inspired by OpenGD's BaseGameLayer sectioning.
// Stores stable caller-provided indices; it does not own game objects.
// Sections use a compact CSR layout: one offsets array plus one contiguous
// object-index array, avoiding one vector object/allocation per section.
class ObjectSectionIndex final {
public:
    explicit ObjectSectionIndex(double sectionWidth = 100.0) noexcept;

    bool valid() const noexcept;
    std::size_t sectionForX(double x) const noexcept;
    void build(std::span<const double> objectXPositions);
    std::span<const std::size_t> objectsInSection(std::size_t section) const noexcept;
    // Appends objects from [firstSection, endSection), then sorts only the newly
    // appended indices to preserve original level-object order deterministically.
    void appendObjectsInSections(std::size_t firstSection, std::size_t endSection,
                                 std::vector<std::size_t>& output) const;
    std::size_t sectionCount() const noexcept;
    std::size_t objectCount() const noexcept;

    // Exact retained vector-capacity bytes (not allocator metadata or process PSS).
    std::size_t estimatedStorageBytes() const noexcept;

private:
    double sectionWidth_;
    std::vector<std::size_t> sectionOffsets_;
    std::vector<std::size_t> objectIndices_;
    std::size_t objectCount_{0};
};

} // namespace falkana::gameplay
