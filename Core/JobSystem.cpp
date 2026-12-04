#include "JobSystem.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <stdexcept>

namespace falkana::core {

struct JobSystem::Impl {
    std::mutex mutex;
    std::condition_variable ready;
    std::deque<std::function<void()>> queue;
    std::vector<std::thread> workers;
    bool stopping{false};
};

JobSystem& JobSystem::instance() {
    static JobSystem pool;
    return pool;
}

JobSystem::JobSystem() : impl_(new Impl) {
    const unsigned int reported = std::thread::hardware_concurrency();
    const unsigned int count = reported > 1 ? std::min(reported - 1, 3U) : 1U;
    impl_->workers.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        impl_->workers.emplace_back([this] {
            for (;;) {
                std::function<void()> task;
                {
                    std::unique_lock lock(impl_->mutex);
                    impl_->ready.wait(lock, [this] {
                        return impl_->stopping || !impl_->queue.empty();
                    });
                    if (impl_->stopping && impl_->queue.empty()) return;
                    task = std::move(impl_->queue.front());
                    impl_->queue.pop_front();
                }
                task();
            }
        });
    }
}

JobSystem::~JobSystem() {
    {
        std::lock_guard lock(impl_->mutex);
        impl_->stopping = true;
    }
    impl_->ready.notify_all();
    for (auto& worker : impl_->workers)
        if (worker.joinable()) worker.join();
    delete impl_;
}

std::size_t JobSystem::workerCount() const noexcept {
    return impl_ ? impl_->workers.size() : 0;
}

void JobSystem::enqueue(std::function<void()> task) {
    {
        std::lock_guard lock(impl_->mutex);
        if (impl_->stopping)
            throw std::runtime_error("Falkana JobSystem is stopping");
        impl_->queue.emplace_back(std::move(task));
    }
    impl_->ready.notify_one();
}

} // namespace falkana::core
