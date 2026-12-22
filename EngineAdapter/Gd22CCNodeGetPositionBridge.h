#pragma once

#include "axmol/scene/Node.h"

#include <cstddef>
#include <type_traits>

namespace falkana::compat {

// Geometry Dash 2.2081's CCPoint is two adjacent 32-bit floats. This is the
// ABI object returned by reference from CCNode::getPosition().
struct CocosPointAbi final {
    float x{};
    float y{};
};
static_assert(sizeof(CocosPointAbi) == 8);
static_assert(alignof(CocosPointAbi) == alignof(float));
static_assert(std::is_standard_layout_v<CocosPointAbi>);

// The resolver must return only a mapped Axmol shadow node. The fallback must
// be a trampoline to the unpatched original CCNode::getPosition body (never
// the patched entry point itself).
using ResolveAxmolNode = ax::Node* (*)(const void* context, const void* originalReceiver);
using OriginalGetPosition = const CocosPointAbi* (*)(const void* originalReceiver);

// ABI-compatible entry thunk for the original Cocos signature:
//   const CCPoint& CCNode::getPosition() const
//
// AArch64 returns a C++ reference as its address in x0. The caller sites
// recorded in Gd22081CallsiteManifest.h immediately read the returned point.
// A thread-local copy avoids exposing Axmol storage or aliasing ax::Vec2 as
// CCPoint. Its reference is valid until the next mapped getPosition thunk call
// on the same thread. Unmapped receivers retain original behavior through the
// supplied trampoline.
inline const CocosPointAbi* dispatchCocosGetPosition(
    const void* context,
    const void* originalReceiver,
    ResolveAxmolNode resolve,
    OriginalGetPosition originalFallback) {
    if (originalReceiver && resolve) {
        if (ax::Node* node = resolve(context, originalReceiver)) {
            const auto position = node->getPosition();
            thread_local CocosPointAbi result{};
            result.x = position.x;
            result.y = position.y;
            return &result;
        }
    }
    return originalFallback ? originalFallback(originalReceiver) : nullptr;
}

} // namespace falkana::compat
