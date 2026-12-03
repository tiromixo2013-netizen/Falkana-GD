#pragma once

#include <cstdint>
#include <string_view>

namespace falkana::mods {

inline constexpr std::uint32_t HostApiMajor = 1;
inline constexpr std::uint32_t HostApiMinor = 0;

enum class Capability : std::uint32_t {
    None          = 0,
    ReadSettings  = 1u << 0,
    WriteSettings = 1u << 1,
    RegisterUi    = 1u << 2,
    ReadLevelData = 1u << 3
};

struct ModMetadata {
    std::string_view id;
    std::string_view name;
    std::string_view version;
    std::uint32_t requiredApiMajor{HostApiMajor};
    std::uint32_t minimumApiMinor{HostApiMinor};
    Capability requestedCapabilities{Capability::None};
};

// The first public API is intentionally narrow. Native dynamic-library loading,
// filesystem access, networking and arbitrary process access are not granted here.
class IMod {
public:
    virtual ~IMod() = default;
    virtual const ModMetadata& metadata() const noexcept = 0;
    virtual bool onLoad() = 0;
    virtual void onEnable() = 0;
    virtual void onDisable() = 0;
    virtual void onUnload() = 0;
};

} // namespace falkana::mods
