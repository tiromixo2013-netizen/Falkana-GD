# Add explicit diagnostics around Axmol's Vulkan backend selection.
# This patch is applied to the pinned FetchContent checkout before compilation.
set(_vk_source "${axmol_SOURCE_DIR}/axmol/rhi/vulkan/GraphicsDeviceVK.cpp")
if(NOT EXISTS "${_vk_source}")
    message(FATAL_ERROR "Pinned Axmol Vulkan source not found: ${_vk_source}")
endif()

file(READ "${_vk_source}" _vk_text)
if(NOT _vk_text MATCHES "FALKANA_VK_INIT_DIAGNOSTICS")
    string(REPLACE
        "auto gladVulkanVer = gladLoaderLoadVulkan(nullptr, nullptr, nullptr);\n    AXLOGI(\"axmol: vulkan gladVulkanVer: {}.{}\", GLAD_VERSION_MAJOR(gladVulkanVer), GLAD_VERSION_MINOR(gladVulkanVer));"
        "auto gladVulkanVer = gladLoaderLoadVulkan(nullptr, nullptr, nullptr);\n    AXLOGI(\"FALKANA_VK_INIT_DIAGNOSTICS: loader version raw=0x{:08x}, decoded={}.{}\", gladVulkanVer, GLAD_VERSION_MAJOR(gladVulkanVer), GLAD_VERSION_MINOR(gladVulkanVer));"
        _vk_text _vk_text)
    string(REPLACE
        "AXLOGW(\"Axmol requires vulkan-1.1\");\n        return false;"
        "AXLOGE(\"FALKANA_VK_INIT_DIAGNOSTICS: Vulkan loader returned version {}.{}, but Axmol requires 1.1\", GLAD_VERSION_MAJOR(gladVulkanVer), GLAD_VERSION_MINOR(gladVulkanVer));\n        return false;"
        _vk_text _vk_text)
    string(REPLACE
        "if (!initializeFactory())\n        return false;\n\n    if (!initializeDevice())\n        return false;"
        "if (!initializeFactory())\n    {\n        AXLOGE(\"FALKANA_VK_INIT_DIAGNOSTICS: initializeFactory returned false\");\n        return false;\n    }\n\n    if (!initializeDevice())\n    {\n        AXLOGE(\"FALKANA_VK_INIT_DIAGNOSTICS: initializeDevice returned false\");\n        return false;\n    }"
        _vk_text _vk_text)
    string(REPLACE
        "return true;\n}\n\nbool GraphicsDeviceImpl::initializeFactory()"
        "AXLOGI(\"FALKANA_VK_INIT_DIAGNOSTICS: Vulkan device initialized successfully\");\n    return true;\n}\n\nbool GraphicsDeviceImpl::initializeFactory()"
        _vk_text _vk_text)
    if(NOT _vk_text MATCHES "FALKANA_VK_INIT_DIAGNOSTICS")
        message(FATAL_ERROR "Failed to apply Vulkan initialization diagnostics to pinned Axmol source")
    endif()
    file(WRITE "${_vk_source}" "${_vk_text}")
endif()
