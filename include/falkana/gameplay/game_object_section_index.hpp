#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>
namespace falkana::gameplay {
// Android 2.2081 GameObject +0x384 is an unsigned 32-bit unique ID.
using SectionObjectId = std::uint32_t;
struct SectionCoordinate {
 std::int32_t outer{}, middle{};
 friend bool operator==(const SectionCoordinate& a,const SectionCoordinate& b) noexcept { return a.outer==b.outer && a.middle==b.middle; }
 friend bool operator<(const SectionCoordinate& a,const SectionCoordinate& b) noexcept { return a.outer<b.outer || (a.outer==b.outer && a.middle<b.middle); }
};
enum class SecondarySectionFamily : std::uint8_t { None, NonEffect, CollisionBlock };
struct SectionInsertion { SectionObjectId object{}; SectionCoordinate section{}; bool collisionBlock{}; bool decoration{}; bool globalSecondary{}; };
struct SectionMembership { std::size_t primaryOrdinal{}; std::optional<std::size_t> secondaryOrdinal; SecondarySectionFamily secondaryFamily{SecondarySectionFamily::None}; bool secondaryIsGlobal{}; };
// Engine-neutral port of the recovered 2.2081 section arrays. Coordinates are
// supplied by the caller; binary coordinate conversion is intentionally separate.
class GameObjectSectionIndex {
public:
 [[nodiscard]] bool add(const SectionInsertion&);
 [[nodiscard]] bool remove(SectionObjectId);
 [[nodiscard]] bool relocate(SectionObjectId, SectionCoordinate);
 // Mirrors sortSectionVector for one non-global secondary bucket.
 [[nodiscard]] bool sortSecondarySection(SectionCoordinate, SecondarySectionFamily);
 // Explicit reset-level pass: sorts every per-section secondary bucket, but
 // deliberately leaves the two global extended-collision vectors untouched.
 [[nodiscard]] std::size_t sortAllSecondarySections();
 [[nodiscard]] const std::vector<SectionObjectId>& primary(SectionCoordinate) const noexcept;
 [[nodiscard]] const std::vector<SectionObjectId>& nonEffect(SectionCoordinate) const noexcept;
 [[nodiscard]] const std::vector<SectionObjectId>& collisionBlocks(SectionCoordinate) const noexcept;
 [[nodiscard]] const std::vector<SectionObjectId>& globalNonEffect() const noexcept;
 [[nodiscard]] const std::vector<SectionObjectId>& globalCollisionBlocks() const noexcept;
 [[nodiscard]] std::optional<SectionMembership> membership(SectionObjectId) const noexcept;
 [[nodiscard]] bool isNonEffectSectionDirty(SectionCoordinate) const noexcept;
 void clearNonEffectSectionDirty(SectionCoordinate) noexcept;
 [[nodiscard]] std::size_t objectCount() const noexcept { return memberships_.size(); }
private:
 using Buckets=std::map<SectionCoordinate,std::vector<SectionObjectId>>;
 struct Record { SectionCoordinate section{}; SectionMembership indices{}; };
 static const std::vector<SectionObjectId>& emptyVector() noexcept;
 static void swapRemove(std::vector<SectionObjectId>&,std::size_t) noexcept;
 void markDirty(SectionCoordinate) noexcept;
 void repairMoved(SectionObjectId,SecondarySectionFamily,bool,std::size_t) noexcept;
 Buckets primary_,nonEffect_,collisionBlocks_;
 std::vector<SectionObjectId> globalNonEffect_,globalCollisionBlocks_;
 std::map<SectionObjectId,Record> memberships_;
 std::map<std::int32_t,std::map<std::uint32_t,std::uint64_t>> dirty_;
};
} // namespace falkana::gameplay
