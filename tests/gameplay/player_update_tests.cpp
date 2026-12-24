#include "falkana/gameplay/player_update.hpp"
#include <cassert>
#include <string>
#include <vector>
using namespace falkana::gameplay;

int main() {
    PlayerState player;
    player.position = {10.0f, 20.0f};
    player.velocity = {3.0f, -2.0f};
    std::vector<std::string> order;
    float jumpDt = 0.0f, moveDt = 0.0f;
    PlayerUpdatePortCallbacks cb;
    cb.deltaScaleConstant = 0.5f;
    cb.runMoveUpdate = true;
    cb.updateJump = [&](PlayerState&, float dt) { order.push_back("jump"); jumpDt = dt; };
    cb.applyVerticalPhysics = [&](PlayerState&, float dt) { order.push_back("vertical"); assert(dt == 0.05f); };
    cb.updateMove = [&](PlayerState&, float dt) { order.push_back("move"); moveDt = dt; };
    cb.calculatePositionDelta = [&](const PlayerState&, float dt) {
        order.push_back("position");
        assert(dt == 0.1f);
        return Vec2{0.3f, -0.2f};
    };
    cb.updateJumpVariables = [&](PlayerState&) { order.push_back("jump-vars"); };
    cb.updateStateVariables = [&](PlayerState&) { order.push_back("state-vars"); };

    PlayerUpdatePort::update(player, 0.1f, cb);
    assert((order == std::vector<std::string>{"jump","vertical","move","position","jump-vars","state-vars"}));
    assert(jumpDt == 0.05f && moveDt == 0.05f);
    assert(player.previousPosition.x == 10.0f && player.previousPosition.y == 20.0f);
    assert(player.position.x > 10.29f && player.position.x < 10.31f);
    assert(player.position.y < 19.81f && player.position.y > 19.79f);
    assert(player.frameDisplacement.x > 0.29f && player.frameDisplacement.y < -0.19f);

    order.clear();
    cb.skipUpdate = true;
    PlayerUpdatePort::update(player, 0.1f, cb);
    assert(order.empty());
}
