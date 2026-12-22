#pragma once

#include <cstdint>

namespace falkana::gd22081::callsite {

// ARM64 instruction fingerprints from the 2.2081 original ELF. These are
// call-site records for the CCNode::getPosition reference-return ABI, not
// runtime patches. A patcher must verify every fingerprint and executable
// mapping before redirecting anything.
struct VirtualCallSite final {
    std::uintptr_t address;
    std::uint32_t expectedInstruction;
    const char* caller;
    const char* receiverEvidence;
    bool receiverConcreteTypeVerified;
};

inline constexpr std::uint32_t kBlrX1 = 0xd63f0020U;

// PlayerObject::updateJump(float): x0 is PlayerObject (this), vtable slot
// +0xc0 is dispatched, and the returned CCPoint* is read at [x0 + 4].
inline constexpr VirtualCallSite kPlayerUpdateJumpGetPositionA{
    0x00634db8U, kBlrX1, "PlayerObject::updateJump(float)",
    "x0 is PlayerObject; call immediately reads returned CCPoint.y", true};

// Second branch in the same method with the same receiver and return use.
inline constexpr VirtualCallSite kPlayerUpdateJumpGetPositionB{
    0x00635410U, kBlrX1, "PlayerObject::updateJump(float)",
    "x0 is PlayerObject; call immediately reads returned CCPoint.y", true};

// PlayerObject::update(float): receiver is loaded from
// [PlayerObject + 0x880] then [that object + 0x2d0]. Initialization traces it
// through GJSpiderSprite/GJRobotSprite animation-array setup, but the exact
// concrete Cocos subclass and ownership are not proven. Do not redirect this
// site until that type and its Axmol shadow lifecycle are established.
inline constexpr VirtualCallSite kPlayerUpdateNestedGetPosition{
    0x0063f7d0U, kBlrX1, "PlayerObject::update(float)",
    "nested animation object at PlayerObject + 0x880, subobject + 0x2d0; concrete type unresolved",
    false};

inline constexpr VirtualCallSite kVerifiedPlayerGetPositionSites[]{
    kPlayerUpdateJumpGetPositionA,
    kPlayerUpdateJumpGetPositionB};

static_assert(kPlayerUpdateJumpGetPositionA.expectedInstruction == 0xd63f0020U);
static_assert(kPlayerUpdateJumpGetPositionB.expectedInstruction == 0xd63f0020U);
static_assert(!kPlayerUpdateNestedGetPosition.receiverConcreteTypeVerified);

} // namespace falkana::gd22081::callsite
