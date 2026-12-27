#include "falkana/gameplay/motion_depth_pipeline.hpp"
#include "falkana/runtime/worker_pool.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<MotionDepthInput> inputs{
        {11, {-0.5f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, 0.25f, true},
        {12, {0.0f, 0.5f, 1.0f}, {0.0f, 0.0f, 1.0f}, 0.75f, true},
        {13, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 1.2f, true},
        {14, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f},
             std::numeric_limits<float>::quiet_NaN(), true}
    };

    falkana::runtime::WorkerPool::Options options;
    options.maxWorkerThreads = 2;
    options.reserveOneCoreForSystem = true;
    falkana::runtime::WorkerPool workers(options);

    const auto serial = MotionDepthPipeline::build(7, 200, 100, inputs);
    const auto parallel = MotionDepthPipeline::build(7, 200, 100, inputs, &workers, 1U);
    assert(serial.frameIndex == 7U && serial.objects.size() == inputs.size());
    assert(parallel.objects.size() == serial.objects.size());

    assert(serial.objects[0].objectId == 11U);
    assert(serial.objects[0].motionValid);
    assert(std::fabs(serial.objects[0].motionUvX + 0.25f) < 0.0001f);
    assert(std::fabs(serial.objects[0].motionPixelsX + 50.0f) < 0.0001f);
    assert(serial.objects[0].depthValid && serial.objects[0].linearDepth == 0.25f);

    assert(serial.objects[1].motionValid);
    assert(std::fabs(serial.objects[1].motionUvY - 0.25f) < 0.0001f);
    assert(serial.objects[2].motionValid == false);
    assert(serial.objects[2].depthValid == false);
    assert(serial.objects[3].motionValid && !serial.objects[3].depthValid);

    for (std::size_t i = 0; i < serial.objects.size(); ++i) {
        assert(serial.objects[i].objectId == parallel.objects[i].objectId);
        assert(serial.objects[i].motionValid == parallel.objects[i].motionValid);
        assert(serial.objects[i].depthValid == parallel.objects[i].depthValid);
        assert(std::fabs(serial.objects[i].motionPixelsX -
                         parallel.objects[i].motionPixelsX) < 0.0001f);
        assert(std::fabs(serial.objects[i].motionPixelsY -
                         parallel.objects[i].motionPixelsY) < 0.0001f);
    }

    const auto noViewport = MotionDepthPipeline::build(8, 0, 100, inputs);
    assert(!noViewport.objects[0].motionValid);
    assert(noViewport.objects[0].depthValid);
    return 0;
}
