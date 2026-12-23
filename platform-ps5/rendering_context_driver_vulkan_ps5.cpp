/*  GridClash PS5 port: Vulkan (RADV from PS5_Vulkan) on VK_KHR_display.  */
/*  Surface setup follows PS5 vkQuake's ps5_window.c (Mihawk, GPL-3.0).    */

#ifdef VULKAN_ENABLED

#include "rendering_context_driver_vulkan_ps5.h"

#include "drivers/vulkan/godot_vulkan.h"

#include <cstdio>

const char *RenderingContextDriverVulkanPS5::_get_platform_surface_extension() const {
	return VK_KHR_DISPLAY_EXTENSION_NAME;
}

RenderingContextDriver::SurfaceID RenderingContextDriverVulkanPS5::surface_create(const void *p_platform_data) {
	const uint32_t want_w = 1920, want_h = 1080;
	VkInstance instance = instance_get();
	uint32_t n = 0;
	if (vkEnumeratePhysicalDevices(instance, &n, nullptr) != VK_SUCCESS || n == 0) {
		fprintf(stderr, "ps5-vk: no physical device\n");
		return SurfaceID();
	}
	n = 1;
	VkPhysicalDevice pd = VK_NULL_HANDLE;
	vkEnumeratePhysicalDevices(instance, &n, &pd);

	uint32_t dc = 0;
	if (vkGetPhysicalDeviceDisplayPropertiesKHR(pd, &dc, nullptr) != VK_SUCCESS || dc == 0) {
		fprintf(stderr, "ps5-vk: no display\n");
		return SurfaceID();
	}
	LocalVector<VkDisplayPropertiesKHR> displays;
	displays.resize(dc);
	vkGetPhysicalDeviceDisplayPropertiesKHR(pd, &dc, displays.ptr());

	uint32_t pc = 0;
	vkGetPhysicalDeviceDisplayPlanePropertiesKHR(pd, &pc, nullptr);
	if (pc == 0) {
		fprintf(stderr, "ps5-vk: no display plane\n");
		return SurfaceID();
	}
	LocalVector<VkDisplayPlanePropertiesKHR> planes;
	planes.resize(pc);
	vkGetPhysicalDeviceDisplayPlanePropertiesKHR(pd, &pc, planes.ptr());

	VkDisplayKHR display = VK_NULL_HANDLE;
	VkDisplayModeKHR mode = VK_NULL_HANDLE;
	VkExtent2D extent = { want_w, want_h };
	for (uint32_t i = 0; i < dc && mode == VK_NULL_HANDLE; i++) {
		uint32_t mc = 0;
		if (vkGetDisplayModePropertiesKHR(pd, displays[i].display, &mc, nullptr) != VK_SUCCESS || mc == 0) {
			continue;
		}
		LocalVector<VkDisplayModePropertiesKHR> modes;
		modes.resize(mc);
		vkGetDisplayModePropertiesKHR(pd, displays[i].display, &mc, modes.ptr());
		for (uint32_t m = 0; m < mc; m++) {
			fprintf(stderr, "ps5-vk: mode %ux%u @ %u mHz\n", modes[m].parameters.visibleRegion.width,
					modes[m].parameters.visibleRegion.height, modes[m].parameters.refreshRate);
		}
		for (uint32_t m = 0; m < mc; m++) {
			if (modes[m].parameters.visibleRegion.width == want_w && modes[m].parameters.visibleRegion.height == want_h) {
				display = displays[i].display;
				mode = modes[m].displayMode;
				break;
			}
		}
		if (mode == VK_NULL_HANDLE) {
			display = displays[i].display;
			mode = modes[0].displayMode;
			extent = modes[0].parameters.visibleRegion;
		}
	}
	if (mode == VK_NULL_HANDLE) {
		fprintf(stderr, "ps5-vk: no display mode\n");
		return SurfaceID();
	}
	uint32_t plane = UINT32_MAX;
	for (uint32_t i = 0; i < pc; i++) {
		if (planes[i].currentDisplay == VK_NULL_HANDLE || planes[i].currentDisplay == display) {
			plane = i;
			break;
		}
	}
	if (plane == UINT32_MAX) {
		fprintf(stderr, "ps5-vk: no plane for display\n");
		return SurfaceID();
	}

	VkDisplaySurfaceCreateInfoKHR ci = {};
	ci.sType = VK_STRUCTURE_TYPE_DISPLAY_SURFACE_CREATE_INFO_KHR;
	ci.displayMode = mode;
	ci.planeIndex = plane;
	ci.planeStackIndex = planes[plane].currentStackIndex;
	ci.transform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	ci.globalAlpha = 1.0f;
	ci.alphaMode = VK_DISPLAY_PLANE_ALPHA_OPAQUE_BIT_KHR;
	ci.imageExtent = extent;

	VkSurfaceKHR vk_surface = VK_NULL_HANDLE;
	VkResult err = vkCreateDisplayPlaneSurfaceKHR(instance, &ci, get_allocation_callbacks(VK_OBJECT_TYPE_SURFACE_KHR), &vk_surface);
	if (err != VK_SUCCESS) {
		fprintf(stderr, "ps5-vk: vkCreateDisplayPlaneSurfaceKHR failed %d\n", (int)err);
		return SurfaceID();
	}
	fprintf(stderr, "ps5-vk: display surface %ux%u\n", extent.width, extent.height);
	Surface *surface = memnew(Surface);
	surface->vk_surface = vk_surface;
	return SurfaceID(surface);
}

#endif
