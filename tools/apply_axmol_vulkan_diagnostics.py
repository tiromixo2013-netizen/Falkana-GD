from pathlib import Path

def replace_once(path: str, old: str, new: str) -> None:
    p = Path(path)
    data = p.read_text(encoding="utf-8")
    count = data.count(old)
    if count != 1:
        raise SystemExit(f"{path}: expected exactly one match, found {count}")
    p.write_text(data.replace(old, new, 1), encoding="utf-8")

replace_once(
    "axmol/axmol/rhi/GraphicsCore.cpp",
    """        auto driver = f->create();
        if (driver->init())
""",
    """        auto driver = f->create();
        AXLOGI("Falkana RHI: trying backend {}", static_cast<int>(f->type()));
        if (driver->init())
"""
)
replace_once(
    "axmol/axmol/rhi/GraphicsCore.cpp",
    """            state().device  = std::move(driver);

            switch (state().backend)
""",
    """            state().device  = std::move(driver);
            AXLOGI("Falkana RHI: backend {} initialized successfully", static_cast<int>(f->type()));

            switch (state().backend)
"""
)
replace_once(
    "axmol/axmol/rhi/GraphicsCore.cpp",
    """        }
    }

    // Fallback branch:
""",
    """        }
        AXLOGE("Falkana RHI: backend {} initialization returned false", static_cast<int>(f->type()));
    }

    // Fallback branch:
"""
)
replace_once(
    "axmol/axmol/rhi/vulkan/GraphicsDeviceVK.cpp",
    """bool GraphicsDeviceImpl::init()
{
    // Load basic Vulkan functions without instance/device
""",
    """bool GraphicsDeviceImpl::init()
{
    AXLOGI("Falkana Vulkan init: entering GraphicsDeviceImpl::init");
    // Load basic Vulkan functions without instance/device
"""
)
replace_once(
    "axmol/axmol/rhi/vulkan/GraphicsDeviceVK.cpp",
    """    VK_VERIFY_EXPR(gladVulkanVer != 0, "Vulkan is not supported on this device!");

    if (GLAD_VERSION_MAJOR(gladVulkanVer) < 1 || GLAD_VERSION_MINOR(gladVulkanVer) < 1)
    {
        AXLOGW("Axmol requires vulkan-1.1");
""",
    """    if (gladVulkanVer == 0)
        AXLOGE("Falkana Vulkan init failed at stage=loader: Vulkan loader or loader entry points unavailable");
    VK_VERIFY_EXPR(gladVulkanVer != 0, "Vulkan is not supported on this device!");

    if (GLAD_VERSION_MAJOR(gladVulkanVer) < 1 || GLAD_VERSION_MINOR(gladVulkanVer) < 1)
    {
        AXLOGE("Falkana Vulkan init failed at stage=api-version: loader reports {}.{}; Vulkan 1.1 is required",
               GLAD_VERSION_MAJOR(gladVulkanVer), GLAD_VERSION_MINOR(gladVulkanVer));
"""
)
replace_once(
    "axmol/axmol/rhi/vulkan/GraphicsDeviceVK.cpp",
    """    if (!initializeFactory())
        return false;

    if (!initializeDevice())
        return false;
""",
    """    if (!initializeFactory())
    {
        AXLOGE("Falkana Vulkan init failed at stage=instance: initializeFactory returned false");
        return false;
    }

    if (!initializeDevice())
    {
        AXLOGE("Falkana Vulkan init failed at stage=device: initializeDevice returned false");
        return false;
    }
"""
)
replace_once(
    "axmol/axmol/rhi/vulkan/GraphicsDeviceVK.cpp",
    """    gladLoaderLoadVulkan(_factory, _physical, _device);

    if (_debugCreateInfo.sType""",
    """    gladLoaderLoadVulkan(_factory, _physical, _device);
    AXLOGI("Falkana Vulkan init: instance, physical device and logical device initialized");

    if (_debugCreateInfo.sType"""
)
replace_once(
    "axmol/axmol/rhi/vulkan/GraphicsDeviceVK.cpp",
    """    VK_VERIFY(vmaCreateAllocator(&allocatorCreateInfo, &_vmaAllocator), "vmaCreateAllocator fail");

    return true;
""",
    """    VK_VERIFY(vmaCreateAllocator(&allocatorCreateInfo, &_vmaAllocator), "vmaCreateAllocator fail");
    AXLOGI("Falkana Vulkan init: VMA allocator initialized; Vulkan backend ready");

    return true;
"""
)
print("Applied 8 verified Vulkan diagnostic edits.")
