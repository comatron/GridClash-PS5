/*  GridClash PS5 port: Vulkan (RADV from PS5_Vulkan) on VK_KHR_display.  */
#pragma once

#ifdef VULKAN_ENABLED

#include "drivers/vulkan/rendering_context_driver_vulkan.h"

class RenderingContextDriverVulkanPS5 : public RenderingContextDriverVulkan {
private:
	virtual const char *_get_platform_surface_extension() const override final;

public:
	SurfaceID surface_create(const void *p_platform_data) override final;

	RenderingContextDriverVulkanPS5() {}
	~RenderingContextDriverVulkanPS5() override {}
};

#endif
