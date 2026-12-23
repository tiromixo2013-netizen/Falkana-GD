#include "CoreWorkDistributor.h"
#include <atomic>
#include <cassert>
#include <vector>
int main() {
    constexpr std::size_t count=10000;
    std::vector<std::atomic<unsigned>> visits(count);
    falkana::core::CoreWorkDistributor::parallelFor(count,[&](std::size_t i){
        visits[i].fetch_add(1,std::memory_order_relaxed);
    });
    for (const auto& v:visits) assert(v.load(std::memory_order_relaxed)==1);
    std::size_t serial=0;
    falkana::core::CoreWorkDistributor::parallelFor(17,[&](std::size_t){++serial;});
    assert(serial==17);
}
