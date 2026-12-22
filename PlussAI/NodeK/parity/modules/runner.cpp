// The NodeK modules, losses and optimizers that module_parity.py compares with torch and TensorFlow.
//
// Each line of the cases file is a kind (for example act.gelu or loss.mse) followed by key=value settings:
//   in=a.bin,b.bin        input tensors (floating inputs are differentiated when sens= is given)
//   p.<name>=file         the value of the named parameter or buffer, set before the forward pass
//   sens=file             the sensitivity the output is multiplied by before the backward pass
//   out=prefix            writes prefix.y.bin, prefix.gx<i>.bin (input gradients) and prefix.gp.<name>.bin
// A case that throws writes its message to <out>.err instead. Everything runs on the CPU in the dtype of the files.
//
// The program is one translation unit: each family of kinds lives in an included file, so the build entry never changes.
#include <pluss/nn.h>

#include "tools/parity/tensor_file.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace nn = pluss::ai::nn;
using pluss::Series;

namespace modparity {

using Settings = std::map<std::string, std::string>;

struct Built {
  Series y;                                            // the output
  std::vector<std::pair<std::string, Series*>> params;  // parameters whose gradient is written
  std::vector<Series> extra;                           // further outputs: prefix.y<i>.bin
  std::shared_ptr<void> keep;                          // the module the parameters point into
};

struct Case {
  const Settings& s;
  std::vector<Series>& in;
  std::map<std::string, Series>& weights;
};

using Handler = std::function<Built(const Case&)>;

inline std::map<std::string, Handler>& registry() {
  static std::map<std::string, Handler> r;
  return r;
}

struct Register {
  Register(const std::string& kind, Handler h) { registry()[kind] = std::move(h); }
};

inline double number(const Settings& s, const std::string& key, double fallback) {
  const auto it = s.find(key);
  return it == s.end() ? fallback : std::stod(it->second);
}
inline std::int64_t integer(const Settings& s, const std::string& key, std::int64_t fallback) {
  const auto it = s.find(key);
  return it == s.end() ? fallback : std::stoll(it->second);
}
inline std::string text(const Settings& s, const std::string& key, const std::string& fallback) {
  const auto it = s.find(key);
  return it == s.end() ? fallback : it->second;
}
inline bool flag(const Settings& s, const std::string& key) { return integer(s, key, 0) != 0; }

inline nn::LossReduction reduction(const Settings& s) {
  const std::string r = text(s, "red", "mean");
  return r == "none" ? nn::LossReduction::None : r == "sum" ? nn::LossReduction::Sum : nn::LossReduction::Mean;
}

// Copies the files named p.<name> into the module's parameters and buffers of the same name.
template <class Module>
void load_weights(Module& module, const std::map<std::string, Series>& weights) {
  const pluss::ai::nn::DisableGrad initialising;
  for (auto& ref : module->named_parameters()) {
    const auto it = weights.find(ref.name);
    if (it != weights.end()) ref.series->copy_(it->second.to(ref.series->platform(), ref.series->scalar_type()));
  }
  for (auto& ref : module->named_buffers()) {
    const auto it = weights.find(ref.name);
    if (it != weights.end()) ref.series->copy_(it->second.to(ref.series->platform(), ref.series->scalar_type()));
  }
}

inline std::vector<std::int64_t> list(const Settings& s, const std::string& key, std::vector<std::int64_t> fallback = {}) {
  const auto it = s.find(key);
  if (it == s.end()) return fallback;
  std::vector<std::int64_t> out;
  std::stringstream stream(it->second);
  for (std::string item; std::getline(stream, item, ',');) out.push_back(std::stoll(item));
  return out;
}
template <std::size_t N>
std::array<std::int64_t, N> fixed(const Settings& s, const std::string& key, std::int64_t fallback) {
  std::array<std::int64_t, N> out;
  const auto v = list(s, key);
  for (std::size_t i = 0; i < N; ++i) out[i] = v.empty() ? fallback : v.size() == 1 ? v[0] : v[i];
  return out;
}
inline pluss::Config config_of(const Series& like) { return pluss::Config{}.with_dtype(like.scalar_type()).with_platform(like.platform()); }

template <class Module>
std::vector<std::pair<std::string, Series*>> parameter_list(Module& module) {
  std::vector<std::pair<std::string, Series*>> out;
  for (auto& ref : module->named_parameters()) out.emplace_back(ref.name, ref.series);
  return out;
}

}  // namespace modparity

#include "kinds_activation.inc"
#include "kinds_loss.inc"
#include "kinds_layer.inc"
#include "kinds_rnn.inc"
#include "kinds_attention.inc"
#include "kinds_optim.inc"

namespace {

// PLUSS_PARITY_DEVICE=mps|cuda: the inputs and weights are placed on that device before the module is built, so the module, its
// forward pass and its gradients run there; what is written back is moved to the host.
pluss::Platform device() {
  const char* name = std::getenv("PLUSS_PARITY_DEVICE");
  if (name == nullptr || std::string(name) == "cpu") return pluss::pCPU;
  return std::string(name) == "mps" ? pluss::pMPS : pluss::pCUDA;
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
    modparity::Settings s;
    for (std::string token; stream >> token;) {
      const std::size_t at = token.find('=');
      s[token.substr(0, at)] = token.substr(at + 1);
    }
    const std::string out = s.at("out");
    try {
      const auto handler = modparity::registry().find(kind);
      PLUSS_CHECK(handler != modparity::registry().end(), "unknown kind " + kind);
      std::vector<Series> in;
      if (s.count("in")) for (const std::string& path : split(s.at("in"), ',')) in.push_back(parity::read(path).to(device()));
      std::map<std::string, Series> weights;
      for (const auto& [key, value] : s)
        if (key.rfind("p.", 0) == 0) weights[key.substr(2)] = parity::read(value).to(device());
      const bool backward = s.count("sens") != 0;
      if (backward)
        for (Series& x : in)
          if (x.scalar_type() == pluss::ScalarType::Float32 || x.scalar_type() == pluss::ScalarType::Float64)
            x.tracks_slope_(true);
      modparity::Case c{s, in, weights};
      // bench=<repetitions>: time the forward and backward pass (two warm-up passes first) and write the median seconds to <out>.time
      if (s.count("bench")) {
        const int reps = std::stoi(s.at("bench"));
        const Series sensitivity = backward ? parity::read(s.at("sens")).to(device()) : Series{};
        std::vector<double> seconds, forward_seconds;
        for (int r = -2; r < reps; ++r) {
          const auto start = std::chrono::steady_clock::now();
          modparity::Built timed = handler->second(c);
          const auto middle = std::chrono::steady_clock::now();
          if (backward) (timed.y * sensitivity).sum().reverse();
          const auto stop = std::chrono::steady_clock::now();
          if (r >= 0) {
            seconds.push_back(std::chrono::duration<double>(stop - start).count());
            forward_seconds.push_back(std::chrono::duration<double>(middle - start).count());
          }
        }
        std::sort(seconds.begin(), seconds.end());
        std::sort(forward_seconds.begin(), forward_seconds.end());
        std::ofstream(out + ".forward") << forward_seconds[forward_seconds.size() / 2] << "\n";
        std::ofstream(out + ".time") << seconds[seconds.size() / 2] << "\n";
        continue;
      }
      modparity::Built built = handler->second(c);
      std::ofstream(out + ".device") << (built.y.platform() == pluss::pCPU ? "cpu" : built.y.platform() == pluss::pMPS ? "mps" : "cuda") << "\n";
      parity::write(out + ".y.bin", built.y);
      for (std::size_t i = 0; i < built.extra.size(); ++i) parity::write(out + ".y" + std::to_string(i + 1) + ".bin", built.extra[i]);
      if (backward) {
        (built.y * parity::read(s.at("sens")).to(device())).sum().reverse();
        for (std::size_t i = 0; i < in.size(); ++i)
          if (in[i].tracks_slope() && in[i].sensitivity().defined())
            parity::write(out + ".gx" + std::to_string(i) + ".bin", in[i].sensitivity());
        for (const auto& [name, series] : built.params)
          if (series->sensitivity().defined()) parity::write(out + ".gp." + name + ".bin", series->sensitivity());
      }
    } catch (const pluss::Error& e) {
      std::ofstream(out + ".err") << e.message();
    } catch (const std::exception& e) {
      std::ofstream(out + ".err") << e.what();
    }
  }
  return 0;
}
