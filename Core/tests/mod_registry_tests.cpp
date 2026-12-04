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
 void onUnload() override { ++unloads; }
 ModMetadata meta{}; int loads{0}, enables{0}, disables{0}, unloads{0};
};
int main() {
 ModRegistry r(Capability::ReadSettings | Capability::RegisterUi);
 auto m = std::make_unique<TestMod>(Capability::ReadSettings); auto* p=m.get();
 assert(r.registerMod(std::move(m))==ModResult::Ok);
 assert(r.state("test.mod")==ModState::Loaded && p->loads==1);
 assert(r.enable("test.mod")==ModResult::Ok && r.state("test.mod")==ModState::Enabled);
 assert(r.disable("test.mod")==ModResult::Ok && r.state("test.mod")==ModState::Disabled);
 assert(r.unload("test.mod")==ModResult::Ok && r.size()==0 && p->unloads==1);
 ModRegistry denied(Capability::ReadSettings);
 auto privileged=std::make_unique<TestMod>(Capability::WriteSettings);
 assert(denied.registerMod(std::move(privileged))==ModResult::PermissionDenied);
 ModRegistry incompatible; auto future=std::make_unique<TestMod>();
 future->meta.requiredApiMajor=HostApiMajor+1;
 assert(incompatible.registerMod(std::move(future))==ModResult::IncompatibleApi);
 return 0;
}
