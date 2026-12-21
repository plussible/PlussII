// The Ice models that model_parity.py compares with the reference implementations.
//
// Each line of the cases file is a kind followed by key=value settings:
//   ice.resnet   depth= classes= channels=
//   ice.vit      classes= image= patch= channels= width= depth= heads= mlp=
//   in=file        the input tensor
//   w=file         a .safetensors file whose names are the model's own (see the harness for the mapping)
//   out=prefix     writes prefix.y.bin (the output), prefix.f<i>.bin (further outputs, e.g. the stage features)
// The model is built in float64 on the CPU, put in evaluation mode, given the weights (every parameter and buffer must be
// present with the right shape: a missing or mismatched name is an error), and run once.
#include <pluss/ai.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include "pluss/ai/ice/io.h"
#include "pluss/ai/ice/models.h"
#include "tools/parity/tensor_file.h"

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace ice = pluss::ai::ice;
using pluss::Series;

namespace {

using Settings = std::map<std::string, std::string>;

std::int64_t integer(const Settings& s, const std::string& key, std::int64_t fallback) {
  const auto it = s.find(key);
  return it == s.end() ? fallback : std::stoll(it->second);
}

void load_all(pluss::nn::Module& net, const std::string& path) {
  const auto saved = ice::io::read_safetensors(path);
  pluss::nn::Module::Snapshot snapshot = net.snapshot();
  std::string problems;
  const auto take = [&](std::vector<pluss::nn::Module::SnapshotEntry>& entries) {
    for (auto& entry : entries) {
      const auto found = saved.find(entry.name);
      if (found == saved.end()) {
        problems += " missing:" + entry.name;
        continue;
      }
      if (found->second.sizes() != entry.value.sizes()) {
        problems += " shape:" + entry.name;
        continue;
      }
      entry.value = found->second.to(pluss::pCPU, entry.value.scalar_type());
    }
  };
  take(snapshot.parameters);
  take(snapshot.buffers);
  PLUSS_CHECK(problems.empty(), "weights do not fit the model:" + problems);
  net.restore(snapshot);
}

std::vector<std::string> split(const std::string& text, char sep) {
  std::vector<std::string> out;
  std::stringstream stream(text);
  for (std::string item; std::getline(stream, item, sep);) out.push_back(item);
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <cases file>\n";
    return 2;
  }
  std::ifstream cases(argv[1]);
  for (std::string line; std::getline(cases, line);) {
    std::stringstream stream(line);
    std::string kind;
    stream >> kind;
    Settings s;
    for (std::string token; stream >> token;) {
      const std::size_t at = token.find('=');
      s[token.substr(0, at)] = token.substr(at + 1);
    }
    const std::string out = s.at("out");
    try {
      const Series x = parity::read(s.at("in"));
      const pluss::nn::DisableGrad no_grad;
      if (kind == "ice.resnet") {
        ice::models::ResNet model(ice::models::ResNetOptions{.depth = static_cast<int>(integer(s, "depth", 18)),
                                                             .classes = integer(s, "classes", 10),
                                                             .channels = integer(s, "channels", 3)});
        model.to(pluss::pCPU, pluss::ScalarType::Float64);
        load_all(model.module(), s.at("w"));
        model.eval();
        parity::write(out + ".y.bin", model.forward(x));
        const auto stages = model.features(x);
        for (std::size_t i = 0; i < stages.size(); ++i) parity::write(out + ".f" + std::to_string(i) + ".bin", stages[i]);
      } else if (kind == "ice.vit") {
        ice::models::VisionTransformer model(ice::models::VisionTransformerOptions{
            .classes = integer(s, "classes", 10), .image = integer(s, "image", 32), .patch = integer(s, "patch", 8),
            .channels = integer(s, "channels", 3), .width = integer(s, "width", 16), .depth = integer(s, "depth", 2),
            .heads = integer(s, "heads", 2), .mlp = integer(s, "mlp", 32)});
        model.to(pluss::pCPU, pluss::ScalarType::Float64);
        load_all(model.module(), s.at("w"));
        model.eval();
        parity::write(out + ".y.bin", model.forward(x));
        parity::write(out + ".f0.bin", model.features(x));
      } else {
        PLUSS_FAIL("unknown kind " + kind);
      }
    } catch (const pluss::Error& e) {
      std::ofstream(out + ".err") << e.message();
    } catch (const std::exception& e) {
      std::ofstream(out + ".err") << e.what();
    }
  }
  return 0;
}
