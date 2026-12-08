// NodeK and Ice with everything placed on MPS.
#include <pluss/ai/ice.h>
#include <pluss/ai/nn.h>
#include <pluss/ai/nn_functional.h>

#include <functional>
#include <iostream>
#include <string>

namespace ice = pluss::ai::ice;
namespace nn = pluss::nn;
using pluss::ScalarType;
using pluss::Series;

namespace {

void run(const std::string& name, const std::function<std::string()>& body) {
  std::cout << name << " | ";
  try {
    std::cout << body();
  } catch (const pluss::Error& e) {
    std::cout << "FAIL " << e.message().substr(0, 160);
  } catch (const std::exception& e) {
    std::cout << "FAIL " << std::string(e.what()).substr(0, 160);
  }
  std::cout << std::endl;
}

std::string where(const Series& s) { return s.platform() == pluss::pCPU ? "cpu" : "gpu"; }

}  // namespace

int main() {
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float32);
  const Series x = pluss::series::randn({64, 4}, cfg, 1).to(pluss::pMPS);
  const Series y = x.slice(1, 0, 1).gt(0.0).to(ScalarType::Float32);

  run("NodeK Fusion train step", [&] {
    auto layer = nn::Fusion(4, 1);
    layer.to(pluss::pMPS);
    const Series out = layer.forward(x);
    (out - y).square().mean().reverse();
    return "OK out=" + where(out);
  });

  const auto train = [&](ice::TrainPlatform platform, bool preset_platform) {
    auto model = ice::Outline(nn::Fusion(4, 8), nn::ReLU(), nn::Fusion(8, 1));
    if (preset_platform) model.to(pluss::pMPS);
    ice::TrainOptions options{};
    options.loss = ice::LossKind::BCEWithLogits;
    options.optimizer = ice::OptimizerKind::Adam;
    options.execution.max_epochs = 2;
    options.batch_size = 16;
    if (platform != ice::TrainPlatform::CPU) options.execution.platform = platform;
    model.learn(x, y, options);
    const Series out = model.infer(x);
    return "OK out=" + where(out);
  };
  run("Ice learn, data+model on MPS, default options", [&] { return train(ice::TrainPlatform::CPU, true); });
  run("Ice learn, data on MPS, platform=GPU", [&] { return train(ice::TrainPlatform::GPU, false); });
}
