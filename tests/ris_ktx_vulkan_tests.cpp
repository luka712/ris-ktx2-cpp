#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <ris_ktxVulkan.hpp>
#include <cstring>

// No GPU in the tests: fake handles and a fake vkGetInstanceProcAddr. ris_ktxVulkanDeviceInfo_ConstructEx()
// only calls vkGetPhysicalDeviceMemoryProperties and vkAllocateCommandBuffers, Destruct only vkFreeCommandBuffers;
// every other function just has to resolve to something non-null.
static int s_fakeObject = 0;
static int s_freeCount = 0;
static VkCommandBuffer s_freedBuffer = VK_NULL_HANDLE;

static void VKAPI_CALL fakeUnused()
{
}

static void VKAPI_CALL fakeGetPhysicalDeviceMemoryProperties(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties* properties)
{
    std::memset(properties, 0, sizeof(*properties));
    properties->memoryTypeCount = 1;
}

static VkResult VKAPI_CALL fakeAllocateCommandBuffers(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* buffers)
{
    buffers[0] = reinterpret_cast<VkCommandBuffer>(&s_fakeObject);
    return VK_SUCCESS;
}

static void VKAPI_CALL fakeFreeCommandBuffers(VkDevice, VkCommandPool, uint32_t, const VkCommandBuffer* buffers)
{
    s_freeCount++;
    s_freedBuffer = buffers[0];
}

static PFN_vkVoidFunction VKAPI_CALL fakeGetDeviceProcAddr(VkDevice, const char* name)
{
    if (std::strcmp(name, "vkAllocateCommandBuffers") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&fakeAllocateCommandBuffers);
    if (std::strcmp(name, "vkFreeCommandBuffers") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&fakeFreeCommandBuffers);
    return &fakeUnused;
}

static PFN_vkVoidFunction VKAPI_CALL fakeGetInstanceProcAddr(VkInstance, const char* name)
{
    if (std::strcmp(name, "vkGetDeviceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&fakeGetDeviceProcAddr);
    if (std::strcmp(name, "vkGetPhysicalDeviceMemoryProperties") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&fakeGetPhysicalDeviceMemoryProperties);
    return &fakeUnused;
}

static PFN_vkVoidFunction VKAPI_CALL emptyGetInstanceProcAddr(VkInstance, const char*)
{
    return nullptr;
}

// Fake non-null handles (dispatchable handles are pointers, non-dispatchable ones pointers or uint64_t).
static VkInstance fakeInstance() { return reinterpret_cast<VkInstance>(&s_fakeObject); }
static VkPhysicalDevice fakePhysicalDevice() { return reinterpret_cast<VkPhysicalDevice>(&s_fakeObject); }
static VkDevice fakeDevice() { return reinterpret_cast<VkDevice>(&s_fakeObject); }
static VkQueue fakeQueue() { return reinterpret_cast<VkQueue>(&s_fakeObject); }
static VkCommandPool fakeCommandPool() { return (VkCommandPool)(uintptr_t)&s_fakeObject; }

TEST_CASE("vulkan - device info functions reject null arguments", "[ris_ktxVulkanDeviceInfo]")
{
    ktxVulkanDeviceInfo vdi = {};
    REQUIRE(ris_ktxVulkanDeviceInfo_CreateEx(fakeInstance(), VK_NULL_HANDLE, fakeDevice(), fakeQueue(), fakeCommandPool(), nullptr, nullptr) == nullptr);
    REQUIRE(ris_ktxVulkanDeviceInfo_Create(fakePhysicalDevice(), VK_NULL_HANDLE, fakeQueue(), fakeCommandPool(), nullptr) == nullptr);
    REQUIRE(ris_ktxVulkanDeviceInfo_ConstructEx(nullptr, fakeInstance(), fakePhysicalDevice(), fakeDevice(), fakeQueue(), fakeCommandPool(), nullptr, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxVulkanDeviceInfo_ConstructEx(&vdi, fakeInstance(), fakePhysicalDevice(), fakeDevice(), VK_NULL_HANDLE, fakeCommandPool(), nullptr, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxVulkanDeviceInfo_Construct(nullptr, fakePhysicalDevice(), fakeDevice(), fakeQueue(), fakeCommandPool(), nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxVulkanDeviceInfo_Construct(&vdi, fakePhysicalDevice(), fakeDevice(), fakeQueue(), VK_NULL_HANDLE, nullptr) == KTX_INVALID_VALUE);

    // No-ops on null.
    ris_ktxVulkanDeviceInfo_Destruct(nullptr);
    ris_ktxVulkanDeviceInfo_Destroy(nullptr);
}

TEST_CASE("vulkan - upload functions reject null arguments", "[ris_ktxTexture2_VkUpload]")
{
    ktxVulkanDeviceInfo vdi = {};
    ktxVulkanTexture vkTexture = {};
    REQUIRE(ris_ktxTexture2_VkUpload(nullptr, &vdi, &vkTexture) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_VkUploadEx(nullptr, &vdi, &vkTexture, VK_IMAGE_TILING_OPTIMAL,
                                       VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) == KTX_INVALID_VALUE);

    ktxTexture2* tex = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromNamedFile("test_files/test_basis_uastc.ktx2", KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &tex) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_VkUpload(tex, nullptr, &vkTexture) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_VkUpload(tex, &vdi, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_VkUploadEx(tex, nullptr, &vkTexture, VK_IMAGE_TILING_OPTIMAL,
                                       VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) == KTX_INVALID_VALUE);
    ris_ktxTexture2_Destroy(tex);

    // No-ops on null.
    ris_ktxVulkanTexture_Destruct(nullptr, fakeDevice(), nullptr);
    ris_ktxVulkanTexture_Destruct(&vkTexture, VK_NULL_HANDLE, nullptr);
}

TEST_CASE("vulkan - ConstructEx resolves the Vulkan functions through vkGetInstanceProcAddr", "[ris_ktxVulkanDeviceInfo_ConstructEx]")
{
    s_freeCount = 0;
    s_freedBuffer = VK_NULL_HANDLE;

    ktxVulkanFunctions functions = {};
    functions.vkGetInstanceProcAddr = &fakeGetInstanceProcAddr;

    ktxVulkanDeviceInfo vdi = {};
    REQUIRE(ris_ktxVulkanDeviceInfo_ConstructEx(&vdi, fakeInstance(), fakePhysicalDevice(), fakeDevice(), fakeQueue(),
                                                fakeCommandPool(), nullptr, &functions) == KTX_SUCCESS);
    REQUIRE(vdi.cmdBuffer == reinterpret_cast<VkCommandBuffer>(&s_fakeObject));
    REQUIRE(vdi.deviceMemoryProperties.memoryTypeCount == 1);
    REQUIRE(vdi.vkFuncs.vkAllocateCommandBuffers == &fakeAllocateCommandBuffers);

    ris_ktxVulkanDeviceInfo_Destruct(&vdi);
    REQUIRE(s_freeCount == 1);
    REQUIRE(s_freedBuffer == reinterpret_cast<VkCommandBuffer>(&s_fakeObject));
}

TEST_CASE("vulkan - CreateEx returns a device info that Destroy frees", "[ris_ktxVulkanDeviceInfo_CreateEx]")
{
    s_freeCount = 0;

    ktxVulkanFunctions functions = {};
    functions.vkGetInstanceProcAddr = &fakeGetInstanceProcAddr;

    ktxVulkanDeviceInfo* vdi = ris_ktxVulkanDeviceInfo_CreateEx(fakeInstance(), fakePhysicalDevice(), fakeDevice(), fakeQueue(),
                                                                fakeCommandPool(), nullptr, &functions);
    REQUIRE(vdi != nullptr);
    ris_ktxVulkanDeviceInfo_Destroy(vdi);
    REQUIRE(s_freeCount == 1);
}

TEST_CASE("vulkan - ConstructEx fails when a Vulkan function cannot be resolved", "[ris_ktxVulkanDeviceInfo_ConstructEx]")
{
    ktxVulkanFunctions functions = {};
    functions.vkGetInstanceProcAddr = &emptyGetInstanceProcAddr;

    ktxVulkanDeviceInfo vdi = {};
    REQUIRE(ris_ktxVulkanDeviceInfo_ConstructEx(&vdi, fakeInstance(), fakePhysicalDevice(), fakeDevice(), fakeQueue(),
                                                fakeCommandPool(), nullptr, &functions) == KTX_NOT_FOUND);
}
