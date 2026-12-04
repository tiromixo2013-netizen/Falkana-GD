#include "ModRegistry.h"
#include <algorithm>
#include <utility>
namespace falkana::mods {
ModRegistry::ModRegistry(Capability hostGranted) noexcept : _hostGranted(hostGranted) {}
ModRegistry::~ModRegistry() { shutdown(); }
bool ModRegistry::validId(std::string_view id) noexcept {
 if (id.empty() || id.size() > 64) return false;
 return std::all_of(id.begin(), id.end(), [](unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
 });
}
ModRegistry::Entry* ModRegistry::find(std::string_view id) noexcept {
 const auto it = std::find_if(_entries.begin(), _entries.end(), [id](const Entry& e) { return e.id == id; });
 return it == _entries.end() ? nullptr : &*it;
}
const ModRegistry::Entry* ModRegistry::find(std::string_view id) const noexcept {
 const auto it = std::find_if(_entries.begin(), _entries.end(), [id](const Entry& e) { return e.id == id; });
 return it == _entries.end() ? nullptr : &*it;
}
ModResult ModRegistry::registerMod(std::unique_ptr<IMod> mod) {
 if (!mod) return ModResult::InvalidMod;
 const auto& m = mod->metadata();
 if (!validId(m.id) || m.name.empty() || m.version.empty()) return ModResult::InvalidMod;
 if (find(m.id)) return ModResult::DuplicateId;
 if (m.requiredApiMajor != HostApiMajor || m.minimumApiMinor > HostApiMinor) return ModResult::IncompatibleApi;
 if (!containsCapabilities(_hostGranted, m.requestedCapabilities)) return ModResult::PermissionDenied;
 Entry e; e.id.assign(m.id); e.instance = std::move(mod);
 try { if (!e.instance->onLoad()) return ModResult::CallbackFailed; }
 catch (...) { return ModResult::CallbackFailed; }
 e.state = ModState::Loaded;
 _entries.emplace_back(std::move(e));
 return ModResult::Ok;
}
ModResult ModRegistry::enable(std::string_view id) {
 auto* e = find(id); if (!e) return ModResult::NotFound;
 if (e->state != ModState::Loaded && e->state != ModState::Disabled) return ModResult::InvalidState;
 try { e->instance->onEnable(); } catch (...) { return ModResult::CallbackFailed; }
 e->state = ModState::Enabled; return ModResult::Ok;
}
ModResult ModRegistry::disable(std::string_view id) {
 auto* e = find(id); if (!e) return ModResult::NotFound;
 if (e->state != ModState::Enabled) return ModResult::InvalidState;
 try { e->instance->onDisable(); } catch (...) { return ModResult::CallbackFailed; }
 e->state = ModState::Disabled; return ModResult::Ok;
}
ModResult ModRegistry::unload(std::string_view id) {
 auto* e = find(id); if (!e) return ModResult::NotFound;
 if (e->state == ModState::Enabled) { const auto r = disable(id); if (r != ModResult::Ok) return r; e = find(id); }
 try { e->instance->onUnload(); } catch (...) { return ModResult::CallbackFailed; }
 e->state = ModState::Unloaded;
 _entries.erase(std::remove_if(_entries.begin(), _entries.end(), [id](const Entry& x) { return x.id == id; }), _entries.end());
 return ModResult::Ok;
}
void ModRegistry::shutdown() noexcept {
 while (!_entries.empty()) {
  const auto id = _entries.back().id;
  (void)unload(id);
  if (find(id)) _entries.pop_back();
 }
}
ModState ModRegistry::state(std::string_view id) const noexcept {
 const auto* e = find(id); return e ? e->state : ModState::Unloaded;
}
std::size_t ModRegistry::size() const noexcept { return _entries.size(); }
} // namespace falkana::mods
