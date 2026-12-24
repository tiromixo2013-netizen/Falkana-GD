# Axmol e0e8181770ff914e54ae33be61dab2595430303c omits ETC2 from its Vulkan
# FeatureType switch. Add an exact sampled-image format query so Environment::supportsETC2()
# reports real Vulkan device support instead of always returning false.
set(FALKANA_AXMOL_VK_DEVICE_SOURCE "${axmol_SOURCE_DIR}/axmol/rhi/vulkan/GraphicsDeviceVK.cpp")
if(NOT EXISTS "${FALKANA_AXMOL_VK_DEVICE_SOURCE}")
    message(FATAL_ERROR "Pinned Axmol Vulkan device source was not found")
endif()

file(READ "${FALKANA_AXMOL_VK_DEVICE_SOURCE}" _falkana_vk_source)

# Reject physical devices below Vulkan 1.1 before building any feature/extension
# chain. Checking the loader alone is insufficient: a loader can be newer than
# the selected physical device. Keep this guard idempotent across CMake reruns.
set(_falkana_vk11_guard [=[
    if (VK_VERSION_MAJOR(props.apiVersion) < 1 ||
        (VK_VERSION_MAJOR(props.apiVersion) == 1 && VK_VERSION_MINOR(props.apiVersion) < 1))
    {
        AXLOGE("Falkana requires Vulkan 1.1 or newer; selected device exposes {}.{}",
               VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion));
        return false;
    }
    AXLOGI("Falkana Vulkan minimum satisfied: physical device API {}.{}",
           VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion));
]=])
string(FIND "${_falkana_vk_source}" "Falkana requires Vulkan 1.1 or newer" _falkana_vk11_already_present)
if(_falkana_vk11_already_present EQUAL -1)
    set(_falkana_vk11_anchor "    vkGetPhysicalDeviceProperties(_physical, &props);")
    string(FIND "${_falkana_vk_source}" "${_falkana_vk11_anchor}" _falkana_vk11_anchor_pos)
    if(_falkana_vk11_anchor_pos EQUAL -1)
        message(FATAL_ERROR "Axmol physical-device property query changed; Vulkan 1.1 guard needs review")
    endif()
    string(REPLACE "${_falkana_vk11_anchor}"
        "${_falkana_vk11_anchor}\n${_falkana_vk11_guard}"
        _falkana_vk_source "${_falkana_vk_source}")
endif()

string(FIND "${_falkana_vk_source}" "case FeatureType::ETC2:" _falkana_etc2_existing)
if(_falkana_etc2_existing EQUAL -1)
    set(_falkana_etc2_case "    case FeatureType::ETC2:\n    {\n        VkFormatProperties fp{};\n        vkGetPhysicalDeviceFormatProperties(_physical, VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK, &fp);\n        return (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0;\n    }\n\n")
    string(FIND "${_falkana_vk_source}" "    case FeatureType::ASTC:\n" _falkana_astc_anchor)
    if(_falkana_astc_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol Vulkan feature switch changed; ETC2 probe patch needs review")
    endif()
    string(REPLACE "    case FeatureType::ASTC:\n" "${_falkana_etc2_case}    case FeatureType::ASTC:\n" _falkana_vk_source "${_falkana_vk_source}")
endif()

# Map Axmol's compressed ETC PixelFormats to Vulkan's ETC2 formats.
# ETC2 RGB is bitstream-compatible with ETC1 RGB; ETC2 RGBA maps to EAC alpha.
set(_falkana_vk_utils "${axmol_SOURCE_DIR}/axmol/rhi/vulkan/UtilsVK.cpp")
if(NOT EXISTS "${_falkana_vk_utils}")
    message(FATAL_ERROR "Pinned Axmol Vulkan format table was not found")
endif()
file(READ "${_falkana_vk_utils}" _falkana_vk_utils_text)
set(_falkana_etc_old [=[
    {VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED},  // ETC1
    {VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED},  // ETC2
    {VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED},  // ETC2A
]=])
set(_falkana_etc_new [=[
    {VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_FORMAT_UNDEFINED,
     VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK},  // ETC1 (ETC2-compatible bitstream)
    {VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_FORMAT_UNDEFINED,
     VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK},  // ETC2
    {VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK, VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK, VK_FORMAT_UNDEFINED,
     VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK},  // ETC2A
]=])
string(FIND "${_falkana_vk_utils_text}" "VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK" _falkana_etc_already_mapped)
if(_falkana_etc_already_mapped EQUAL -1)
    string(FIND "${_falkana_vk_utils_text}" "${_falkana_etc_old}" _falkana_etc_anchor)
    if(_falkana_etc_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol ETC PixelFormat table changed; compressed ETC mapping needs review")
    endif()
    string(REPLACE "${_falkana_etc_old}" "${_falkana_etc_new}" _falkana_vk_utils_text "${_falkana_vk_utils_text}")
    file(WRITE "${_falkana_vk_utils}" "${_falkana_vk_utils_text}")
endif()

# Query the exact ASTC block size selected by Falkana's asset policy.
string(FIND "${_falkana_vk_source}" "VK_FORMAT_ASTC_4x4_UNORM_BLOCK" _falkana_astc4x4)
if(NOT _falkana_astc4x4 EQUAL -1)
    string(REPLACE "VK_FORMAT_ASTC_4x4_UNORM_BLOCK" "VK_FORMAT_ASTC_6x6_UNORM_BLOCK"
                   _falkana_vk_source "${_falkana_vk_source}")
endif()

# Query the EDS feature through the same Features2 chain used by Axmol.
set(_falkana_eds_query [=[
    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT supportedExtDynState{};
    supportedExtDynState.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
    if (hasExtension(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME))
    {
        supportedExtDynState.pNext = supportedFeatures2.pNext;
        supportedFeatures2.pNext = &supportedExtDynState;
    }
]=])
string(FIND "${_falkana_vk_source}" "supportedExtDynState{}" _falkana_eds_query_already_present)
if(_falkana_eds_query_already_present EQUAL -1)
    string(FIND "${_falkana_vk_source}" "    if (!vulkan12OrNewer && hasExtension(VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME))" _falkana_query_anchor)
    if(_falkana_query_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol Vulkan feature query insertion point changed; review EDS patch")
    endif()
    string(REPLACE
        "    if (!vulkan12OrNewer && hasExtension(VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME))"
        "${_falkana_eds_query}\n    if (!vulkan12OrNewer && hasExtension(VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME))"
        _falkana_vk_source "${_falkana_vk_source}")
endif()

set(_falkana_eds_enable [=[
    // Extended Dynamic State is optional. Never put an unsupported feature in
    // the device-create pNext chain.
    if (hasExtension(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME) &&
        supportedExtDynState.extendedDynamicState)
    {
        VkPhysicalDeviceExtendedDynamicStateFeaturesEXT enabledExtDynState{};
        enabledExtDynState.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
        enabledExtDynState.extendedDynamicState = VK_TRUE;
        featureChain.push(enabledExtDynState);
        _vkCaps.extendedDynamicStateSupported = true;
        AXLOGI("axmol: VK_EXT_extended_dynamic_state feature enabled");
    }
    else
    {
        AXLOGW("axmol: extendedDynamicState feature unavailable; using baked InputAssemblyState");
    }
]=])
set(_falkana_eds_old [=[
    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extDynState{};
    extDynState.sType                = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
    extDynState.extendedDynamicState = VK_TRUE;
    featureChain.push(extDynState);
]=])
string(FIND "${_falkana_vk_source}" "${_falkana_eds_old}" _falkana_eds_old_pos)
if(NOT _falkana_eds_old_pos EQUAL -1)
    string(REPLACE "${_falkana_eds_old}" "${_falkana_eds_enable}" _falkana_vk_source "${_falkana_vk_source}")
else()
    string(FIND "${_falkana_vk_source}" "supportedExtDynState.extendedDynamicState" _falkana_eds_already_patched)
    if(_falkana_eds_already_patched EQUAL -1)
        message(FATAL_ERROR "Axmol EDS enable block changed; review Vulkan feature patch")
    endif()
endif()

# EDS2/3 is optional. Use baked pipeline state until its complete feature set
# is queried, avoiding unsupported feature bits in vkCreateDevice.
set(_falkana_eds23_old [=[
    if (dynState3Props.dynamicPrimitiveTopologyUnrestricted &&
        hasExtension(VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME) &&
        hasExtension(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME))
    {
        deviceExtensions.push_back(VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME);
        deviceExtensions.push_back(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME);

        _vkCaps.dynamicPrimitiveTopologyUnrestricted = true;

        extDynState2.sType                 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT;
        extDynState2.extendedDynamicState2 = VK_TRUE;
        featureChain.push(extDynState2);

        extDynState3.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT;
        featureChain.push(extDynState3);

        AXLOGI("axmol: Extended Dynamic State 2/3 enabled");
    }
    else
    {
        AXLOGW(
            "axmol: dynamicPrimitiveTopologyUnrestricted not supported or extensions missing, fallback to baked "
            "InputAssemblyState");
    }
]=])
set(_falkana_eds23_new [=[
    AXLOGI("axmol: Extended Dynamic State 2/3 disabled; using baked InputAssemblyState");
]=])
string(FIND "${_falkana_vk_source}" "${_falkana_eds23_old}" _falkana_eds23_pos)
if(NOT _falkana_eds23_pos EQUAL -1)
    string(REPLACE "${_falkana_eds23_old}" "${_falkana_eds23_new}" _falkana_vk_source "${_falkana_vk_source}")
endif()

# Remove Axmol's unconditional extension-only capability flag.
set(_falkana_ext_cap_old [=[
        _vkCaps.extendedDynamicStateSupported = true;
]=])
string(FIND "${_falkana_vk_source}" "${_falkana_ext_cap_old}" _falkana_ext_cap_pos)
if(NOT _falkana_ext_cap_pos EQUAL -1)
    string(REPLACE "${_falkana_ext_cap_old}" "" _falkana_vk_source "${_falkana_vk_source}")
endif()

file(WRITE "${FALKANA_AXMOL_VK_DEVICE_SOURCE}" "${_falkana_vk_source}")
