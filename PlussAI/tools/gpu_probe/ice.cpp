// Trains Ice models on the platform named by argv[1] (cpu, mps or cuda) and prints one line per model with the score.
// Not part of the CMake build; compile with the flags of any PlussAI test.
#include <pluss/ai/ice.h>
#include <pluss/mic.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace ice = pluss::ai::ice;
using pluss::Config;
using pluss::ScalarType;
using pluss::Series;

namespace {

pluss::ai::TrainPlatform platform_of(const std::string& target) {
  return target == "cpu" ? pluss::ai::TrainPlatform::CPU : pluss::ai::TrainPlatform::GPU;
}

struct Data {
  Series x = pluss::series::undefined();
  Series y = pluss::series::undefined();
};

// Always built on the CPU: Ice moves the data to the platform itself.
Data classification(std::int64_t rows, bool regression) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const Series x = pluss::series::randn({rows, 4}, cfg, 42);
  const Series w = pluss::make_series(std::vector<float>{2.0F, -3.0F, 1.0F, 0.5F}, std::vector<std::int64_t>{4, 1}, cfg);
  const Series signal = x.matmul(w).add(pluss::series::randn({rows, 1}, cfg, 43).mul(0.1));
  return Data{x, regression ? signal : signal.gt(0.0).to(cfg.platform, cfg.dtype)};
}

}  // namespace

int main(int argc, char** argv) {
  const std::string target = argc > 1 ? argv[1] : "cpu";
  std::cout << "target " << target << "\n";
  const std::vector<std::pair<std::string, std::function<double()>>> cases = {
      {"outline classification",
       [&] {
         const Data d = classification(600, false);
         auto model = ice::Outline(pluss::nn::Fusion(4, 16), pluss::nn::ReLU(), pluss::nn::Fusion(16, 1));
         ice::TrainOptions o{};
         o.loss = ice::LossKind::BCEWithLogits;
         o.optimizer = ice::OptimizerKind::Adam;
         o.execution.max_epochs = 60;
         o.execution.platform = platform_of(target);
         o.batch_size = 64;
         o.learning_rate = 0.05;
         o.validation.split_ratio = 0.15;
         o.seed = 7;
         model.learn(d.x, d.y, o);
         return model.assess(d.x, d.y, ice::LossKind::BCEWithLogits).metric;
       }},
      {"outline regression",
       [&] {
         const Data d = classification(600, true);
         auto model = ice::Outline(pluss::nn::Fusion(4, 16), pluss::nn::ReLU(), pluss::nn::Fusion(16, 1));
         ice::TrainOptions o{};
         o.loss = ice::LossKind::MSE;
         o.optimizer = ice::OptimizerKind::Adam;
         o.execution.max_epochs = 60;
         o.execution.platform = platform_of(target);
         o.batch_size = 64;
         o.learning_rate = 0.02;
         o.validation.split_ratio = 0.15;
         o.seed = 7;
         model.learn(d.x, d.y, o);
         return model.assess(d.x, d.y, ice::LossKind::MSE).loss;
       }},
  };
  int failed = 0;
  for (const auto& [name, run] : cases) {
    try {
      std::cout << name << " | OK score=" << run() << "\n";
    } catch (const std::exception& e) {
      ++failed;
      std::string m = e.what();
      std::replace(m.begin(), m.end(), '\n', ' ');
      std::cout << name << " | FAIL " << m.substr(0, 400) << "\n";
    }
  }
  return failed;
}
