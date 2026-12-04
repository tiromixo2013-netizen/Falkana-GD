#include "ModRegistry.h"
#include <cassert>
#include <memory>
using namespace falkana::mods;
class TestMod final : public IMod {
public:
 explicit TestMod(Capability requested = Capability::None) { meta = {"test.mod","Test Mod","1.0.0",HostApiMajor,HostApiMinor,requested}; }
 const ModMetadata& metadata() const noexcept override { return meta; }
 bool onLoad() override { ++loads; return true; }
 void onEnable() override { ++enables; }
 void onDisable() override { ++disables; }
 void onUnload() override { ++unloads; if (unloadCounter) ++*unloadCounter; }
 ModMetadata meta{}; int loads{0}, enables{0}, disables{0}, unloads{0}; int* unloadCounter{nullptr};
};
int main() {
 ModRegistry r(Capability::ReadSettings | Capability::RegisterUi);
 int unloadCount = 0;
 auto m = std::make_unique<TestMod>(Capability::ReadSettings);
 m->unloadCounter = &unloadCount;
 assert(r.registerMod(std::move(m)) == ModResult::Ok);
 assert(r.state("test.mod") == ModState::Loaded);
 assert(r.enable("test.mod") == ModResult::Ok && r.state("test.mod") == ModState::Enabled);
 assert(r.disable("test.mod") == ModResult::Ok && r.state("test.mod") == ModState::Disabled);
 assert(r.unload("test.mod") == ModResult::Ok && r.size() == 0 && unloadCount == 1);
 ModRegistry denied(Capability::ReadSettings);
 auto privileged = std::make_unique<TestMod>(Capability::WriteSettings);
 assert(denied.registerMod(std::move(privileged)) == ModResult::PermissionDenied);
 ModRegistry incompatible;
 auto future = std::make_unique<TestMod>();
 future->meta.requiredApiMajor = HostApiMajor + 1;
 assert(incompatible.registerMod(std::move(future)) == ModResult::IncompatibleApi);
 return 0;
}
