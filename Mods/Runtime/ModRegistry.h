#pragma once
#include "ModAPI.h"
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
namespace falkana::mods {
enum class ModState : std::uint8_t { Rejected, Loaded, Enabled, Disabled, Unloaded };
enum class ModResult : std::uint8_t { Ok, InvalidMod, DuplicateId, IncompatibleApi, PermissionDenied, NotFound, InvalidState, CallbackFailed };
constexpr std::uint32_t capabilityBits(Capability value) noexcept { return static_cast<std::uint32_t>(value); }
constexpr Capability operator|(Capability a, Capability b) noexcept { return static_cast<Capability>(capabilityBits(a) | capabilityBits(b)); }
constexpr bool containsCapabilities(Capability granted, Capability requested) noexcept {
 return (capabilityBits(granted) & capabilityBits(requested)) == capabilityBits(requested);
}
class ModRegistry final {
public:
 explicit ModRegistry(Capability hostGranted = Capability::None) noexcept;
 ~ModRegistry();
 ModRegistry(const ModRegistry&) = delete;
 ModRegistry& operator=(const ModRegistry&) = delete;
 ModResult registerMod(std::unique_ptr<IMod> mod);
 ModResult enable(std::string_view id);
 ModResult disable(std::string_view id);
 ModResult unload(std::string_view id);
 void shutdown() noexcept;
 ModState state(std::string_view id) const noexcept;
 std::size_t size() const noexcept;
private:
 struct Entry { std::unique_ptr<IMod> instance; std::string id; ModState state{ModState::Rejected}; };
 Entry* find(std::string_view id) noexcept;
 const Entry* find(std::string_view id) const noexcept;
 static bool validId(std::string_view id) noexcept;
 Capability _hostGranted;
 std::vector<Entry> _entries;
};
} // namespace falkana::mods
