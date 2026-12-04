#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <future>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace falkana::core {

// Small bounded worker pool for CPU-only preparation. Never call Axmol APIs
// from jobs; scene graph and Vulkan submission remain on the render thread.
class JobSystem final {
public:
    static JobSystem& instance();

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    std::size_t workerCount() const noexcept;

    template <class Fn>
    void parallelFor(std::size_t count, Fn&& fn) {
        if (count == 0) return;
        const std::size_t workers = std::min(workerCount(), count);
        if (workers <= 1 || count < 512) {
            for (std::size_t i = 0; i < count; ++i) fn(i);
            return;
        }

        const std::size_t chunk = (count + workers - 1) / workers;
        std::vector<std::future<void>> jobs;
        jobs.reserve(workers);
        for (std::size_t w = 0; w < workers; ++w) {
            const std::size_t begin = w * chunk;
            const std::size_t end = std::min(count, begin + chunk);
            if (begin >= end) break;
            jobs.emplace_back(submit([begin, end, &fn] {
                for (std::size_t i = begin; i < end; ++i) fn(i);
            }));
        }
        for (auto& job : jobs) job.get();
    }

    template <class Fn>
    auto submit(Fn&& fn) -> std::future<std::invoke_result_t<Fn>> {
        using Result = std::invoke_result_t<Fn>;
        auto task = std::make_shared<std::packaged_task<Result()>>(std::forward<Fn>(fn));
        auto future = task->get_future();
        enqueue([task] { (*task)(); });
        return future;
    }

private:
    JobSystem();
    ~JobSystem();
    void enqueue(std::function<void()> task);
    struct Impl;
    Impl* impl_{nullptr};
};

} // namespace falkana::core
