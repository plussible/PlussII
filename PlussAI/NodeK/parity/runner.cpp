// The NodeK operations run_parity.py and benchmark.py compare with torch.

#include <pluss/ai/interpolate.h>
#include <pluss/nn.h>
#include <pluss/ai/pad.h>
#include <pluss/ai/pooling.h>

#include "tools/parity/runner.h"

namespace {

using parity::integer;
using parity::numbers;
using parity::pair_of;
using parity::Settings;

pluss::ai::InterpolationMode interpolation(const std::string& name) {
  using Mode = pluss::ai::InterpolationMode;
  if (name == "nearest") return Mode::Nearest;
  if (name == "nearest-exact") return Mode::NearestExact;
  return name == "bicubic" ? Mode::Bicubic : Mode::Bilinear;
}

pluss::Series run(const std::string& op, const Settings& s, const pluss::Series& x) {
  if (op == "interpolate") {
    pluss::ai::InterpolateOptions how{interpolation(s.at("mode")), integer(s, "align") != 0, integer(s, "aa") != 0};
    return pluss::ai::interpolate(x, pair_of(s, "size"), how);
  }
  if (op == "pad") {
    const std::vector<double> p = numbers(s.at("padding"));
    using Mode = pluss::ai::PadMode;
    const std::string& name = s.at("mode");
    const Mode mode = name == "reflect" ? Mode::Reflect : name == "replicate" ? Mode::Replicate
                      : name == "circular" ? Mode::Circular : Mode::Constant;
    return pluss::ai::pad(x, {static_cast<std::int64_t>(p[0]), static_cast<std::int64_t>(p[1]),
                              static_cast<std::int64_t>(p[2]), static_cast<std::int64_t>(p[3])},
                          mode, std::stod(s.at("value")));
  }
  if (op == "max_pool" || op == "avg_pool") {
    pluss::ai::PoolOptions how;
    how.kernel = pair_of(s, "kernel");
    how.stride = pair_of(s, "stride");
    how.padding = pair_of(s, "padding");
    how.same = s.count("same") != 0;
    if (op == "max_pool") {
      how.dilation = pair_of(s, "dilation");
    } else {
      how.count_include_pad = integer(s, "include") != 0;
      if (s.count("divisor")) how.divisor_override = integer(s, "divisor");
    }
    how.ceil_mode = integer(s, "ceil") != 0;
    return op == "max_pool" ? pluss::ai::max_pool2d(x, how) : pluss::ai::avg_pool2d(x, how);
  }
  if (op == "adaptive_pool") {
    return pluss::ai::adaptive_pool2d(x, pair_of(s, "size"),
                                      s.at("mode") == "max" ? pluss::ai::PoolKind::Max : pluss::ai::PoolKind::Average);
  }
  // The runner differentiates with respect to the case's input, so each argument of a convolution has its own name.
  if (op == "conv" || op == "conv_weight" || op == "conv_bias") {
    const auto given = [&](const char* name) {
      return s.count(name) ? parity::read(s.at(name)).to(x.platform()) : pluss::series::undefined();
    };
    const pluss::Series input = op == "conv" ? x : given("input");
    const pluss::Series weight = op == "conv_weight" ? x : given("weight");
    const pluss::Series bias = op == "conv_bias" ? x : given("bias");
    if (s.count("same")) {
      return pluss::nn::conv2d(input, weight, bias, pluss::nn::same_padding, pair_of(s, "stride"), pair_of(s, "dilation"),
                               integer(s, "groups"));
    }
    return pluss::nn::conv2d(input, weight, bias, pair_of(s, "stride"), pair_of(s, "padding"), pair_of(s, "dilation"),
                             integer(s, "groups"));
  }
  if (op == "grid_sample" || op == "grid_points") {
    const auto given = [&](const char* name) { return parity::read(s.at(name)).to(x.platform()); };
    pluss::nn::SampleOptions how;
    how.mode = interpolation(s.at("mode"));
    how.padding = s.at("outside") == "border" ? pluss::nn::SamplePadding::Border : pluss::nn::SamplePadding::Zeros;
    how.align_corners = integer(s, "align") != 0;
    return pluss::nn::grid_sample(op == "grid_sample" ? x : given("input"), op == "grid_points" ? x : given("grid"), how);
  }
  if (op == "transpose" || op == "transpose_weight") {
    const auto given = [&](const char* name) {
      return s.count(name) ? parity::read(s.at(name)).to(x.platform()) : pluss::series::undefined();
    };
    return pluss::nn::conv_transpose2d(op == "transpose" ? x : given("input"), op == "transpose" ? given("weight") : x,
                                       given("bias"), pair_of(s, "stride"), pair_of(s, "padding"), pair_of(s, "extra"),
                                       pair_of(s, "dilation"), integer(s, "groups"));
  }
  // Norms, each with a weight and bias; batch norm also with the running values it is given.
  if (op == "group_norm" || op == "batch_norm" || op == "batch_eval") {
    const auto given = [&](const char* name) { return parity::read(s.at(name)).to(x.platform()); };
    if (op == "group_norm") return pluss::nn::group_norm(x, integer(s, "groups"), given("weight"), given("bias"));
    pluss::Series mean = given("mean");
    pluss::Series variance = given("variance");
    return pluss::nn::batch_norm(x, mean, variance, given("weight"), given("bias"), op == "batch_norm");
  }
  PLUSS_FAIL("parity: unknown operation " + op);
}

}  // namespace

int main(int argc, char** argv) { return parity::run_cases(argc, argv, run); }
