#include "ce_runtime/instance/headless_instance.hpp"
#include "ce_runtime/rendering/renderer.hpp"

namespace CE {
    HeadlessInstance::HeadlessInstance(EngineArguements& args) {
        static Renderer::GPUDeviceHandle gpu_device = std::make_shared<Renderer::GPUDevice>(
            Renderer::GPUDevice{
                .device = nullptr,
                .backend = RendererBackend::None,
            }
        );
        
        InitialiseBase(true, gpu_device, args, "");
    }
    
    InstanceRuntimeConf HeadlessInstance::PrepareRuntimeData() {
        return {
                .headless = true,
                .renderer_name = "headless",
        };
    }
}