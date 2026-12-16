#!/usr/bin/env python3
"""Apply sampled, read-only vkQueuePresentKHR diagnostics to a fetched ANGLE tree.

This intentionally logs the Vulkan WSI handoff result only. VK_SUCCESS means the
presentation request was accepted by the Vulkan presentation engine; it does
not prove that SurfaceFlinger displayed the image on the panel.
"""
from pathlib import Path
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: apply-angle-present-trace.py <ANGLE source directory>")

angle = Path(sys.argv[1]).resolve()
source = angle / "src/libANGLE/renderer/vulkan/CommandQueue.cpp"
if not source.is_file():
    raise SystemExit(f"ANGLE CommandQueue.cpp not found: {source}")

text = source.read_text(encoding="utf-8")
marker = "FALKANA_VK_PRESENT"
if marker in text:
    print("FALKANA_ANGLE_PRESENT_TRACE_PATCH=ALREADY_APPLIED")
    raise SystemExit(0)

include_anchor = "#include <algorithm>\n"
if text.count(include_anchor) != 1:
    raise SystemExit("ANGLE CommandQueue.cpp include anchor changed; refusing unsafe patch")
text = text.replace(include_anchor, include_anchor + "#include <atomic>\n#include <cstdint>\n", 1)

debug_anchor = '#include "common/system_utils.h"\n'
if text.count(debug_anchor) != 1:
    raise SystemExit("ANGLE CommandQueue.cpp debug include anchor changed; refusing unsafe patch")
text = text.replace(debug_anchor, '#include "common/debug.h"\n' + debug_anchor, 1)

counter_anchor = "constexpr bool kOutputVmaStatsString = false;\n"
if text.count(counter_anchor) != 1:
    raise SystemExit("ANGLE CommandQueue.cpp anonymous-namespace anchor changed; refusing unsafe patch")
text = text.replace(
    counter_anchor,
    counter_anchor + "std::atomic<uint64_t> gFalkanaVkPresentTraceCount{0};\n",
    1,
)

old = """VkResult CommandQueue::queuePresent(egl::ContextPriority contextPriority,
                                    const VkPresentInfoKHR &presentInfo)
{
    std::lock_guard<angle::SimpleMutex> lock(mQueueSubmitMutex);
    VkQueue queue = getQueue(contextPriority);
    return VK_CALL(vkQueuePresentKHR, queue, &presentInfo);
}"""
new = """VkResult CommandQueue::queuePresent(egl::ContextPriority contextPriority,
                                    const VkPresentInfoKHR &presentInfo)
{
    std::lock_guard<angle::SimpleMutex> lock(mQueueSubmitMutex);
    VkQueue queue = getQueue(contextPriority);
    const VkResult result = VK_CALL(vkQueuePresentKHR, queue, &presentInfo);

    // Keep diagnostics cheap: first four presents, then one sample per 120.
    // Always report errors. No waits, readbacks, queue changes or extra Vulkan calls.
    const uint64_t sequence =
        gFalkanaVkPresentTraceCount.fetch_add(1, std::memory_order_relaxed) + 1;
    const bool sampled = sequence <= 4 || (sequence % 120) == 0;
    const uint32_t imageIndex =
        (presentInfo.swapchainCount > 0 && presentInfo.pImageIndices != nullptr)
            ? presentInfo.pImageIndices[0]
            : UINT32_MAX;

    if (result == VK_SUCCESS)
    {
        if (sampled)
        {
            INFO() << "FALKANA_VK_PRESENT sequence=" << sequence
                   << " result=VK_SUCCESS swapchains=" << presentInfo.swapchainCount
                   << " image_index=" << imageIndex
                   << " wait_semaphores=" << presentInfo.waitSemaphoreCount;
        }
    }
    else
    {
        ERR() << "FALKANA_VK_PRESENT sequence=" << sequence
              << " result=" << static_cast<int>(result)
              << " swapchains=" << presentInfo.swapchainCount
              << " image_index=" << imageIndex
              << " wait_semaphores=" << presentInfo.waitSemaphoreCount;
    }
    return result;
}"""
if text.count(old) != 1:
    raise SystemExit("ANGLE CommandQueue::queuePresent anchor changed; refusing unsafe patch")

text = text.replace(old, new, 1)
source.write_text(text, encoding="utf-8")
print("FALKANA_ANGLE_PRESENT_TRACE_PATCH=APPLIED")
print("FALKANA_ANGLE_PRESENT_TRACE_FILE=src/libANGLE/renderer/vulkan/CommandQueue.cpp")
