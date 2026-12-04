# Axmol e0e8181770ff914e54ae33be61dab2595430303c omits ETC2 from its Vulkan
# FeatureType switch. Add an exact sampled-image format query so Environment::supportsETC2()
# reports real Vulkan device support instead of always returning false.
set(FALKANA_AXMOL_VK_DEVICE_SOURCE "${axmol_SOURCE_DIR}/axmol/rhi/vulkan/GraphicsDeviceVK.cpp")
if(NOT EXISTS "${FALKANA_AXMOL_VK_DEVICE_SOURCE}")
    message(FATAL_ERROR "Pinned Axmol Vulkan device source was not found")
endif()

file(READ "${FALKANA_AXMOL_VK_DEVICE_SOURCE}" _falkana_vk_source)
string(FIND "${_falkana_vk_source}" "case FeatureType::ETC2:" _falkana_etc2_existing)
if(_falkana_etc2_existing EQUAL -1)
    set(_falkana_etc2_case "    case FeatureType::ETC2:\n    {\n        VkFormatProperties fp{};\n        vkGetPhysicalDeviceFormatProperties(_physical, VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK, &fp);\n        return (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0;\n    }\n\n")
    string(FIND "${_falkana_vk_source}" "    case FeatureType::ASTC:\n" _falkana_astc_anchor)
    if(_falkana_astc_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol Vulkan feature switch changed; ETC2 probe patch needs review")
    endif()
    string(REPLACE "    case FeatureType::ASTC:\n" "${_falkana_etc2_case}    case FeatureType::ASTC:\n" _falkana_vk_source "${_falkana_vk_source}")
    file(WRITE "${FALKANA_AXMOL_VK_DEVICE_SOURCE}" "${_falkana_vk_source}")
endif()

# Query the exact ASTC block size selected by Falkana's asset policy.
string(FIND "${_falkana_vk_source}" "VK_FORMAT_ASTC_4x4_UNORM_BLOCK" _falkana_astc4x4)
if(NOT _falkana_astc4x4 EQUAL -1)
    string(REPLACE "VK_FORMAT_ASTC_4x4_UNORM_BLOCK" "VK_FORMAT_ASTC_6x6_UNORM_BLOCK"
                   _falkana_vk_source "${_falkana_vk_source}")
    file(WRITE "${FALKANA_AXMOL_VK_DEVICE_SOURCE}" "${_falkana_vk_source}")
endif()
