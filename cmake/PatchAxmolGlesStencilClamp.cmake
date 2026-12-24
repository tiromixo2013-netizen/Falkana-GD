# Add GLES saturating stencil increment/decrement semantics to the pinned Axmol Vulkan backend.
# Axmol exposes only wrapping stencil operations; GLES GL_INCR/GL_DECR require clamp.
set(_falkana_rhi_types "${axmol_SOURCE_DIR}/axmol/rhi/RHITypes.h")
set(_falkana_vk_stencil "${axmol_SOURCE_DIR}/axmol/rhi/vulkan/DepthStencilStateVK.cpp")
if(NOT EXISTS "${_falkana_rhi_types}" OR NOT EXISTS "${_falkana_vk_stencil}")
    message(FATAL_ERROR "Pinned Axmol stencil sources were not found")
endif()

file(READ "${_falkana_rhi_types}" _falkana_types_text)
set(_falkana_enum_old [=[
    INCREMENT_WRAP,
    DECREMENT_WRAP
]=])
set(_falkana_enum_new [=[
    INCREMENT_WRAP,
    DECREMENT_WRAP,
    INCREMENT_CLAMP,
    DECREMENT_CLAMP
]=])
string(FIND "${_falkana_types_text}" "INCREMENT_CLAMP" _falkana_enum_done)
if(_falkana_enum_done EQUAL -1)
    string(FIND "${_falkana_types_text}" "${_falkana_enum_old}" _falkana_enum_anchor)
    if(_falkana_enum_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol StencilOp enum changed; cannot add GLES clamp operations")
    endif()
    string(REPLACE "${_falkana_enum_old}" "${_falkana_enum_new}" _falkana_types_text "${_falkana_types_text}")
    file(WRITE "${_falkana_rhi_types}" "${_falkana_types_text}")
endif()

file(READ "${_falkana_vk_stencil}" _falkana_vk_text)
set(_falkana_vk_old [=[
    case StencilOp::DECREMENT_WRAP:
        return VK_STENCIL_OP_DECREMENT_AND_WRAP;
]=])
set(_falkana_vk_new [=[
    case StencilOp::DECREMENT_WRAP:
        return VK_STENCIL_OP_DECREMENT_AND_WRAP;
    case StencilOp::INCREMENT_CLAMP:
        return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
    case StencilOp::DECREMENT_CLAMP:
        return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
]=])
string(FIND "${_falkana_vk_text}" "StencilOp::INCREMENT_CLAMP" _falkana_vk_done)
if(_falkana_vk_done EQUAL -1)
    string(FIND "${_falkana_vk_text}" "${_falkana_vk_old}" _falkana_vk_anchor)
    if(_falkana_vk_anchor EQUAL -1)
        message(FATAL_ERROR "Axmol Vulkan stencil mapping changed; cannot add GLES clamp operations")
    endif()
    string(REPLACE "${_falkana_vk_old}" "${_falkana_vk_new}" _falkana_vk_text "${_falkana_vk_text}")
    file(WRITE "${_falkana_vk_stencil}" "${_falkana_vk_text}")
endif()
