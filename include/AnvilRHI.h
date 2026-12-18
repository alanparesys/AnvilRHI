////
// AnvilRHI (Vulkan)
////

#pragma once

#include "ARHI_Types.h"

#if !defined( ANVIL_RHI_VULKAN ) && !defined( ANVIL_RHI_OPENGL )
#define ANVIL_RHI_VULKAN
#endif

#if defined( ANVIL_RHI_VULKAN )
#include "ARHI_Log.h"
#include "Vulkan/VK_Buffer.h"
#include "Vulkan/VK_Device.h"
#include "Vulkan/VK_Pipeline.h"
#include "Vulkan/VK_SwapChain.h"
#endif