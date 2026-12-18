#pragma once

#include <vulkan/vulkan.h>

#include "file_handler.hpp"

#include <vector>

struct VulkanEngine
{
    VkInstance vkInstance {};
    VkPhysicalDevice vkPhysicalDevice {};
    VkDevice vkDevice {};
    VkQueue vkQueue {};
    VkCommandPool vkCommandPool {};
    VkCommandBuffer vkCommandBuffer {};

    VkBuffer vkInputBuffer {};
    VkDeviceMemory vkInputBufferDeviceMemory {};
    VkBuffer vkOutputBuffer {};
    VkDeviceMemory vkOutputBufferDeviceMemory {};

    VkDeviceSize inputBufferSize {24};
    VkDeviceSize outputBufferSize {12};

    void cleanup()
    {
        if(vkInputBuffer != NULL) {vkDestroyBuffer(vkDevice,vkInputBuffer,nullptr);vkInputBuffer={};}
        if(vkInputBufferDeviceMemory != NULL) {vkFreeMemory(vkDevice,vkInputBufferDeviceMemory,nullptr);vkInputBufferDeviceMemory={};}

        if(vkOutputBuffer != NULL) {vkDestroyBuffer(vkDevice,vkOutputBuffer,nullptr);vkOutputBuffer={};}
        if(vkOutputBufferDeviceMemory != NULL) {vkFreeMemory(vkDevice,vkOutputBufferDeviceMemory,nullptr);vkOutputBufferDeviceMemory={};}

        if(vkCommandPool != NULL) {vkDestroyCommandPool(vkDevice,vkCommandPool,nullptr);vkCommandPool={}; vkCommandBuffer = {};}

        if(vkDevice != NULL) {vkDestroyDevice(vkDevice,nullptr);vkDevice={};}
        if(vkQueue != NULL) {vkQueue = {};}

        if(vkInstance != NULL) {vkDestroyInstance(vkInstance,nullptr);vkInstance={};}
        if(vkPhysicalDevice != NULL) {vkPhysicalDevice={};}
    }
};

inline VulkanEngine vulkanEngine{};
constexpr uint32_t IAPETUS_API_VERSION = VK_API_VERSION_1_4;

#define CLEANUP() do \
{ \
    vulkanEngine.cleanup(); \
} \
while(false) \

inline bool setupVulkanForIapetus()
{
    uint32_t providedApiVersion {};
    VkResult vkResultForEnumerationOfTheInstanceVersion = vkEnumerateInstanceVersion(&providedApiVersion);
    if(vkResultForEnumerationOfTheInstanceVersion != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }
    if(providedApiVersion < IAPETUS_API_VERSION)
    {
        CLEANUP();
        return false;
    }

    VkApplicationInfo vkAppInfo = VkApplicationInfo(VK_STRUCTURE_TYPE_APPLICATION_INFO,NULL,NULL,0,"Iapetus",0,IAPETUS_API_VERSION);

    VkInstanceCreateInfo vkInstanceCreateInfo = VkInstanceCreateInfo(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,NULL,0,&vkAppInfo,0,nullptr,0,nullptr);
    VkResult vkCreationErrorResult = vkCreateInstance(&vkInstanceCreateInfo,nullptr,&vulkanEngine.vkInstance);

    if (vkCreationErrorResult != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    uint32_t deviceCount {};
    VkResult vkEnumeratingDevicesErrorResult = vkEnumeratePhysicalDevices(vulkanEngine.vkInstance,&deviceCount,NULL);

    if (vkEnumeratingDevicesErrorResult != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    if(deviceCount == 0)
    {
        CLEANUP();
        return false;
    }

    std::vector<VkPhysicalDevice> vkDevices(deviceCount);
    VkPhysicalDevice* vkDevicesPtr = vkDevices.data();

    VkResult vkEnumeratingDevicesErrorResult2 = vkEnumeratePhysicalDevices(vulkanEngine.vkInstance,&deviceCount,vkDevicesPtr);

    if (vkEnumeratingDevicesErrorResult2 != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    VkPhysicalDeviceProperties vkDeviceProperties;

    for (uint32_t i=0;i<deviceCount;i++)
    {
        vkGetPhysicalDeviceProperties(vkDevices[i],&vkDeviceProperties);

        if (vkDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
        {
            if(vkDeviceProperties.apiVersion >= IAPETUS_API_VERSION)
            {
                vulkanEngine.vkPhysicalDevice = vkDevices[i];
                break;
            }
        }
    }

    if (!vulkanEngine.vkPhysicalDevice)
    {
        for (uint32_t i=0;i<deviceCount;i++)
        {   
            vkGetPhysicalDeviceProperties(vkDevices[i],&vkDeviceProperties);

            if (vkDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
            {
                if(vkDeviceProperties.apiVersion >= IAPETUS_API_VERSION)
                {
                    vulkanEngine.vkPhysicalDevice = vkDevices[i];
                    break;
                }
            }  
        }
    }

    if (!vulkanEngine.vkPhysicalDevice)
    {
        CLEANUP();
        return false;
    }

    uint32_t queueFamilyPropertyCounter {};

    vkGetPhysicalDeviceQueueFamilyProperties(vulkanEngine.vkPhysicalDevice,&queueFamilyPropertyCounter,NULL);

    if(queueFamilyPropertyCounter == 0)
    {
        CLEANUP();
        return false;
    }

    std::vector<VkQueueFamilyProperties> vkQueueProperties(queueFamilyPropertyCounter);
    VkQueueFamilyProperties* vkQueuePropertiesPtr = vkQueueProperties.data();

    vkGetPhysicalDeviceQueueFamilyProperties(vulkanEngine.vkPhysicalDevice,&queueFamilyPropertyCounter,vkQueuePropertiesPtr);

    uint32_t computeQueueFamilyIndex {};
    bool foundComputeQueueFamilyIndex = false;

    for (uint32_t i=0;i<queueFamilyPropertyCounter;i++)
    {
        if ((vkQueueProperties[i].queueFlags & VK_QUEUE_COMPUTE_BIT) != 0)
        {
            if(vkQueueProperties[i].queueCount > 0)
            {
                computeQueueFamilyIndex = i;
                foundComputeQueueFamilyIndex = true;
                break;
            }
        }
    }

    if (foundComputeQueueFamilyIndex == false)
    {
        CLEANUP();
        return false;
    }

    float queuePriority {1.0f};

    VkDeviceQueueCreateInfo vkDeviceQueueCreateInfo = VkDeviceQueueCreateInfo(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,NULL,0,computeQueueFamilyIndex,1,&queuePriority);
    VkDeviceCreateInfo vkDeviceCreateInfo = VkDeviceCreateInfo(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,NULL,0,1,&vkDeviceQueueCreateInfo,0,NULL,0,NULL,NULL);
    VkResult vkResultForActualDeviceCreation = vkCreateDevice(vulkanEngine.vkPhysicalDevice,&vkDeviceCreateInfo,nullptr,&vulkanEngine.vkDevice);

    if (vkResultForActualDeviceCreation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    vkGetDeviceQueue(vulkanEngine.vkDevice,computeQueueFamilyIndex,0,&vulkanEngine.vkQueue);

    // command pool

    VkCommandPoolCreateInfo vkCommandPoolInfo = VkCommandPoolCreateInfo(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,NULL,0,computeQueueFamilyIndex);
    VkResult vkCommandPoolResult = vkCreateCommandPool(vulkanEngine.vkDevice,&vkCommandPoolInfo,nullptr,&vulkanEngine.vkCommandPool);

    if (vkCommandPoolResult != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    // command buffer

    VkCommandBufferAllocateInfo  vkCommandBufferAllocationInfo = VkCommandBufferAllocateInfo(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,NULL,vulkanEngine.vkCommandPool,VK_COMMAND_BUFFER_LEVEL_PRIMARY,1 /*1 command buffer*/);
    VkResult vkResultForCommandBufferAllocation = vkAllocateCommandBuffers(vulkanEngine.vkDevice,&vkCommandBufferAllocationInfo,&vulkanEngine.vkCommandBuffer);

    if (vkResultForCommandBufferAllocation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    // create buffer objects

    VkBufferCreateInfo vkInputBufferCreateInfo = VkBufferCreateInfo(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,NULL,0,vulkanEngine.inputBufferSize,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,VK_SHARING_MODE_EXCLUSIVE,0,nullptr);
    VkResult vkResultForInputBufferCreation = vkCreateBuffer(vulkanEngine.vkDevice,&vkInputBufferCreateInfo,nullptr,&vulkanEngine.vkInputBuffer);

    if(vkResultForInputBufferCreation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    VkBufferCreateInfo vkOutputBufferCreateInfo = VkBufferCreateInfo(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,NULL,0,vulkanEngine.outputBufferSize,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,VK_SHARING_MODE_EXCLUSIVE,0,nullptr);
    VkResult vkResultForOutputBufferCreation = vkCreateBuffer(vulkanEngine.vkDevice,&vkOutputBufferCreateInfo,nullptr,&vulkanEngine.vkOutputBuffer);

    if(vkResultForOutputBufferCreation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    // allocate inputBuffer memory

    VkMemoryRequirements vkInputMemoryRequirements {};
    vkGetBufferMemoryRequirements(vulkanEngine.vkDevice,vulkanEngine.vkInputBuffer,&vkInputMemoryRequirements);

    VkPhysicalDeviceMemoryProperties vkPhysicalDeviceMemoryProperties {};
    vkGetPhysicalDeviceMemoryProperties(vulkanEngine.vkPhysicalDevice,&vkPhysicalDeviceMemoryProperties);

    uint32_t inputMemoryTypeIndex {};
    bool inputFoundMemoryType {false};

    for (uint32_t i{0};i<vkPhysicalDeviceMemoryProperties.memoryTypeCount;i++)
    {
        if((vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) == (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
        {
            if((vkInputMemoryRequirements.memoryTypeBits & (1u << i)) != 0)
            {
                inputMemoryTypeIndex = i;
                inputFoundMemoryType = true;
                break;
            }
        }
    }

    if(inputFoundMemoryType == false)
    {
        CLEANUP();
        return false;
    }

    VkMemoryAllocateInfo vkInputBufferAllocateCreateInfo = VkMemoryAllocateInfo(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,NULL,vkInputMemoryRequirements.size,inputMemoryTypeIndex);
    VkResult vkResultForInputBufferMemoryAllocation = vkAllocateMemory(vulkanEngine.vkDevice,&vkInputBufferAllocateCreateInfo,nullptr,&vulkanEngine.vkInputBufferDeviceMemory);

    if(vkResultForInputBufferMemoryAllocation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    VkResult vkResultforInputBufferBinding = vkBindBufferMemory(vulkanEngine.vkDevice,vulkanEngine.vkInputBuffer,vulkanEngine.vkInputBufferDeviceMemory,0);

    if(vkResultforInputBufferBinding != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    // allocate outputBuffer memory

    VkMemoryRequirements vkOutputMemoryRequirements {};
    vkGetBufferMemoryRequirements(vulkanEngine.vkDevice,vulkanEngine.vkOutputBuffer,&vkOutputMemoryRequirements);

    uint32_t outputMemoryTypeIndex {};
    bool outputFoundMemoryType {false};

    for (uint32_t i{0};i<vkPhysicalDeviceMemoryProperties.memoryTypeCount;i++)
    {
        if((vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) == (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
        {
            if((vkOutputMemoryRequirements.memoryTypeBits & (1u << i)) != 0)
            {
                outputMemoryTypeIndex = i;
                outputFoundMemoryType = true;
                break;
            }
        }
    }

    if(outputFoundMemoryType == false)
    {
        CLEANUP();
        return false;
    }

    VkMemoryAllocateInfo vkOutputBufferAllocateCreateInfo = VkMemoryAllocateInfo(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,NULL,vkOutputMemoryRequirements.size,outputMemoryTypeIndex);
    VkResult vkResultForOutputBufferMemoryAllocation = vkAllocateMemory(vulkanEngine.vkDevice,&vkOutputBufferAllocateCreateInfo,nullptr,&vulkanEngine.vkOutputBufferDeviceMemory);

    if(vkResultForOutputBufferMemoryAllocation != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    VkResult vkResultforOutputBufferBinding = vkBindBufferMemory(vulkanEngine.vkDevice,vulkanEngine.vkOutputBuffer,vulkanEngine.vkOutputBufferDeviceMemory,0);

    if(vkResultforOutputBufferBinding != VK_SUCCESS)
    {
        CLEANUP();
        return false;
    }

    auto computeShaderCode = loadShader(L"libs/Hyperion/Shaders/test.spv");

    VkShaderModuleCreateInfo computeShaderModuleInfo = VkShaderModuleCreateInfo(VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,NULL,0,shaderBuffer.used,shaderBuffer.memory);
    VkShaderModule computeShaderModule;

    vkCreateShaderModule(vulkanEngine.vkDevice,&computeShaderModuleInfo,nullptr,&computeShaderModule);

    VkPipelineShaderStageCreateInfo computeShaderStageInfo{};
    computeShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    computeShaderStageInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    computeShaderStageInfo.module = computeShaderModule;
    computeShaderStageInfo.pName = "main";

    return true;
}