#include "CoreWorkDistributor.h"
#include <atomic>
#include <cassert>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>
#include <vector>

int main() {
    constexpr std::size_t count = 10000;
    std::vector<std::atomic<unsigned>> visits(count);
    std::mutex idsMutex;
    std::set<std::thread::id> workerIds;
    falkana::core::CoreWorkDistributor::parallelFor(
        count, [&](std::size_t i) {
            visits[i].fetch_add(1, std::memory_order_relaxed);
            std::lock_guard<std::mutex> lock(idsMutex);
            workerIds.insert(std::this_thread::get_id());
        });
    for (const auto& visit : visits)
        assert(visit.load(std::memory_order_relaxed) == 1);
    if (std::thread::hardware_concurrency() > 1)
        assert(workerIds.size() > 1);

    std::size_t serialCount = 0;
    falkana::core::CoreWorkDistributor::parallelFor(
        17, [&](std::size_t) { ++serialCount; });
    assert(serialCount == 17);

    bool propagated = false;
    try {
        falkana::core::CoreWorkDistributor::parallelFor(
            4096, [](std::size_t i) {
                if (i == 3) throw std::runtime_error("worker exception");
            });
    } catch (const std::runtime_error&) {
        propagated = true;
    }
    assert(propagated);
    return 0;
}
