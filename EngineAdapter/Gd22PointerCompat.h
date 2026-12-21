#pragma once

#include "CocosNodeBindingRegistry.h"

#include "axmol/base/PointerEvent.h"
#include "axmol/base/PointerEventListener.h"
#include "axmol/scene/Node.h"

#include <cstddef>
#include <functional>
#include <unordered_map>

namespace falkana::engine {

// Cocos targeted-touch style bridge over Axmol's native pointer dispatcher.
// A successful onDown claims the pointer; swallowTouches additionally stops
// propagation to lower-priority listeners, matching Cocos swallow semantics.
class Gd22PointerCompat final {
public:
    struct Sample {
        intptr_t pointerId{-1};
        ax::PointerType pointerType{ax::PointerType::Touch};
        int button{-1};
        float pressure{1.0f};
        ax::Vec2 point{};
        ax::Vec2 previousPoint{};
        ax::Vec2 worldPoint{};
    };

    struct Callbacks {
        std::function<bool(const Sample&)> onDown;
        std::function<void(const Sample&)> onMove;
        std::function<void(const Sample&)> onUp;
        std::function<void(const Sample&)> onCancel;
    };

    explicit Gd22PointerCompat(compat::CocosNodeBindingRegistry& bindings)
        : _bindings(bindings) {}
    ~Gd22PointerCompat();

    Gd22PointerCompat(const Gd22PointerCompat&) = delete;
    Gd22PointerCompat& operator=(const Gd22PointerCompat&) = delete;

    // priority == 0 uses scene-graph order; nonzero uses fixed priority.
    bool registerForOriginalNode(const void* original, ax::Node& node,
                                 Callbacks callbacks, int priority = 0,
                                 bool swallowTouches = false);
    bool removeForOriginalNode(const void* original);
    bool removeForSubtree(ax::Node& root);
    void removeAll();
    std::size_t size() const noexcept { return _listeners.size(); }

private:
    static Sample makeSample(const ax::PointerEvent& event);

    compat::CocosNodeBindingRegistry& _bindings;
    ax::EventDispatcher* _dispatcher{nullptr}; // Director-owned
    std::unordered_map<const void*, ax::PointerEventListener*> _listeners;
};

} // namespace falkana::engine
