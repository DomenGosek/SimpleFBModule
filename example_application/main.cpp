/**
 * Server application
 */

#include <iostream>
#include <opendaq/opendaq.h>
#include <opendaq/function_block.h>     // For FunctionBlock
#include <opendaq/signal.h>             // For SignalType, DomainRuleType

#define MODULE_PATH "../example_module"

using namespace daq;

// ---------------------- ExampleIIRFilterBlock class ----------------------
class ExampleIIRFilterBlock : public FunctionBlock {
public:
    ExampleIIRFilterBlock()
        : FunctionBlock("ExampleIIRFilterBlock")
    {
        // Add input port
        addInputPort("Input", SignalType::Scalar, DomainRuleType::Linear);

        // Add output port
        addOutputPort("Output", SignalType::Scalar, DomainRuleType::Linear);
    }

    // Process available samples once
    void process() {
        if (getInputPorts().empty()) return;

        StreamReader<double> reader(getInputPorts()[0].getSignal());
        std::vector<double> buffer(64);
        size_t readCount = buffer.size();

        reader.read(buffer.data(), &readCount);

        for (size_t i = 0; i < readCount; ++i) {
            double output = 0.5 * buffer[i] + 0.5 * lastOutput_;
            lastOutput_ = output;
            getOutputPorts()[0].sendValue(output);
        }
    }

private:
    double lastOutput_;
};

int main(int /*argc*/, const char* /*argv*/[])
{
    const auto instance = InstanceBuilder().addModulePath(MODULE_PATH).build();
    // Devices and other function blocks
    auto referenceDevice = instance.addDevice("daqref://device0");
    auto renderer = instance.addFunctionBlock("RefFBModuleRenderer");
    auto exampleModule = instance.addFunctionBlock("ExampleScalingModule");

    // Create the IIR filter as its actual derived type
    auto IIRFilterBlock = std::make_shared<ExampleIIRFilterBlock>();
    auto IIRFilter = instance.addFunctionBlock(IIRFilterBlock);

    // Configure example module
    exampleModule.setPropertyValue("Scale", 3);
    exampleModule.setPropertyValue("Offset", -2);

    // Connect signals
    exampleModule.getInputPorts()[0].connect(referenceDevice.getSignalsRecursive()[0]);
    renderer.getInputPorts()[0].connect(referenceDevice.getSignalsRecursive()[0]);
    renderer.getInputPorts()[1].connect(exampleModule.getSignals()[0]);
    IIRFilter.getInputPorts()[0].connect(referenceDevice.getSignalsRecursive()[0]);

    // Setup stream reader directly on the derived object — no casting
    IIRFilterBlock->setupStreamReader();

    // Get available function block types
    auto types = instance.getAvailableFunctionBlockTypes();
    for (auto& type : types) {
        std::cout << "Available block: " << type << std::endl;
    }

    std::cout << "Press \"enter\" to exit the application..." << std::endl;
    std::cin.get();
    return 0;
}
