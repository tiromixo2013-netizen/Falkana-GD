#include "Gd22081GlDrawApi.h"
#include "Gd22081GlBufferApi.h"

#include <atomic>

namespace falkana::gd22081 {
namespace {
std::atomic<Gd22081GlDrawApi*> g_drawApi{nullptr};
std::atomic<Gd22081GlBufferApi*> g_bufferApi{nullptr};
}

void installGd22081GlDrawApi(Gd22081GlDrawApi* api,
                             Gd22081GlBufferApi* buffers) noexcept {
    g_bufferApi.store(buffers, std::memory_order_release);
    g_drawApi.store(api, std::memory_order_release);
}

void uninstallGd22081GlDrawApi(Gd22081GlDrawApi* api) noexcept {
    auto* expected = api;
    if (g_drawApi.compare_exchange_strong(expected, nullptr,
            std::memory_order_acq_rel, std::memory_order_acquire))
        g_bufferApi.store(nullptr, std::memory_order_release);
}

GlDrawEnum takeGd22081GlDrawError() noexcept {
    auto* api = g_drawApi.load(std::memory_order_acquire);
    return api ? api->getError() : GL_NO_ERROR_VALUE;
}

} // namespace falkana::gd22081

extern "C" {

void glDrawArrays(falkana::gd22081::GlDrawEnum mode,
                  falkana::gd22081::GlDrawInt first,
                  falkana::gd22081::GlDrawSize count) {
    if (auto* api = falkana::gd22081::g_drawApi.load(std::memory_order_acquire))
        (void)api->drawArrays(mode, first, count);
}

void glDrawElements(falkana::gd22081::GlDrawEnum mode,
                    falkana::gd22081::GlDrawSize count,
                    falkana::gd22081::GlDrawEnum type,
                    const void* indices) {
    auto* api = falkana::gd22081::g_drawApi.load(std::memory_order_acquire);
    auto* buffers = falkana::gd22081::g_bufferApi.load(std::memory_order_acquire);
    if (!api || !buffers)
        return;
    const auto elementBuffer = buffers->boundBuffer(falkana::gd22081::GL_ELEMENT_ARRAY_BUFFER_VALUE);
    (void)api->drawElementsPointer(mode, count, type, indices, elementBuffer);
}

} // extern "C"
