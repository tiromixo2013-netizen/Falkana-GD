#include "Gd22PointerCompat.h"

#include "axmol/base/Director.h"
#include "axmol/base/EventDispatcher.h"

#include <memory>
#include <vector>

namespace falkana::engine {

Gd22PointerCompat::~Gd22PointerCompat() {
    removeAll();
}

Gd22PointerCompat::Sample Gd22PointerCompat::makeSample(const ax::PointerEvent& event) {
    Sample sample;
    sample.pointerId = event.getPointerId();
    sample.pointerType = event.getPointerType();
    sample.button = event.getButton();
    sample.pressure = event.getPressure();
    sample.point = event.getPoint();
    sample.previousPoint = event.getPrevPoint();
    sample.worldPoint = event.getWorldPoint();
    return sample;
}

bool Gd22PointerCompat::registerForOriginalNode(
    const void* original, ax::Node& node, Callbacks callbacks,
    int priority, bool swallowTouches) {
    if (!original || _listeners.find(original) != _listeners.end())
        return false;

    const auto binding = _bindings.findOriginal(original);
    if (!binding || _bindings.resolve(*binding) != &node)
        return false;

    auto* director = ax::Director::getInstance();
    auto* dispatcher = director ? director->getEventDispatcher() : nullptr;
    if (!dispatcher)
        return false;

    auto* listener = ax::PointerEventListener::create();
    if (!listener)
        return false;

    auto sharedCallbacks = std::make_shared<Callbacks>(std::move(callbacks));
    // Cocos targeted touch delegates are prioritized by scene graph but are
    // not clipped to the target node's content rectangle.
    listener->onPointerHitTest = [](ax::PointerEvent*, ax::Vec3* hitPoint) {
        if (hitPoint)
            *hitPoint = ax::Vec3::zero;
        return true;
    };
    listener->onPointerDown = [sharedCallbacks, swallowTouches](ax::PointerEvent* event) {
        if (!event || !sharedCallbacks->onDown)
            return false;
        const bool accepted = sharedCallbacks->onDown(makeSample(*event));
        if (accepted && swallowTouches)
            event->stopPropagation();
        return accepted;
    };
    listener->onPointerMove = [sharedCallbacks](ax::PointerEvent* event) {
        if (event && sharedCallbacks->onMove)
            sharedCallbacks->onMove(makeSample(*event));
    };
    listener->onPointerUp = [sharedCallbacks](ax::PointerEvent* event) {
        if (event && sharedCallbacks->onUp)
            sharedCallbacks->onUp(makeSample(*event));
    };
    listener->onPointerCancel = [sharedCallbacks](ax::PointerEvent* event) {
        if (event && sharedCallbacks->onCancel)
            sharedCallbacks->onCancel(makeSample(*event));
    };

    if (priority == 0)
        dispatcher->addEventListenerWithSceneGraphPriority(listener, &node);
    else
        dispatcher->addEventListenerWithFixedPriority(listener, priority);

    // EventDispatcher owns/attaches the listener. EventListener::isAttached()
    // is protected in this Axmol revision, so registration success is based
    // on the validated dispatcher + listener path above.
    _dispatcher = dispatcher;
    _listeners.emplace(original, listener);
    return true;
}

bool Gd22PointerCompat::removeForOriginalNode(const void* original) {
    const auto it = _listeners.find(original);
    if (it == _listeners.end())
        return false;

    if (_dispatcher)
        _dispatcher->removeEventListener(it->second);
    _listeners.erase(it);
    return true;
}

bool Gd22PointerCompat::removeForSubtree(ax::Node& root) {
    std::vector<ax::Node*> stack{&root};
    while (!stack.empty()) {
        auto* node = stack.back();
        stack.pop_back();
        if (!node)
            continue;

        const auto& children = node->getChildren();
        for (auto* child : children)
            stack.push_back(child);

        const auto binding = _bindings.findAxmol(node);
        if (binding)
            removeForOriginalNode(binding->original);
    }
    return true;
}

void Gd22PointerCompat::removeAll() {
    if (_dispatcher) {
        for (const auto& entry : _listeners)
            _dispatcher->removeEventListener(entry.second);
    }
    _listeners.clear();
    _dispatcher = nullptr;
}

} // namespace falkana::engine
