#pragma once

#include "pluss/ai/nn_grad.h"

#include "../Module.h"
#include <pluss/ai/conv.h>

#include <array>
#include <cmath>
#include <utility>

namespace pluss::ai::nn {

struct ConvOptions {
  std::int64_t in_channels = 1;
  std::int64_t out_channels = 1;
  std::array<std::int64_t, 2> kernel_size{3, 3};
  std::array<std::int64_t, 2> stride{1, 1};
  std::array<std::int64_t, 2> padding{0, 0};
  std::array<std::int64_t, 2> dilation{1, 1};
  std::int64_t groups = 1;
  bool bias = true;
  Config cfg = ::pluss::detail::nn::default_cfg_();
  std::uint64_t seed = 0;
  bool same = false;  // TensorFlow's "SAME" padding (pluss::ai::same_padding); padding is then left at 0
};

// The settings of a square convolution beyond its channels and kernel: Conv2d(3, 16, 3, {.padding = 1}).
struct ConvArgs {
  std::int64_t stride = 1;
  std::int64_t padding = 0;
  std::int64_t dilation = 1;
  std::int64_t groups = 1;
  bool bias = true;
  bool same = false;  // TensorFlow's "SAME" padding
};

namespace detail {

// torch's default for convolution weights: uniform within 1 / sqrt(weight.size(1) * kernel area), the bias likewise.
// Fills the existing storage, so registration is not disturbed.
inline void reset_kernel_(Series& weight, Series& bias, const Config& cfg, std::uint64_t seed) {
  const ::pluss::ai::nn::DisableGrad initialising;  // setting values is not part of any computation
  const double fan_in = static_cast<double>(weight.sizes()[1] * weight.sizes()[2] * weight.sizes()[3]);
  const double bound = 1.0 / std::sqrt(fan_in);
  weight.copy_(::pluss::detail::nn::uniform_(weight.sizes(), -bound, bound, cfg, seed));
  if (bias.defined()) bias.copy_(::pluss::detail::nn::uniform_(bias.sizes(), -bound, bound, cfg, seed + 1ULL));
}

}  // namespace detail

class PLUSS_API ConvImpl final : public Module {
public:
  explicit ConvImpl(ConvOptions options) : Module(true), options_(std::move(options)) {
    // register_parameters_() allocates real (defined) storage for
    // weight_/bias_ and registers each immediately after -- see
    // FusionImpl's identical fix and Module::parameter_record()'s contract.
    register_parameters_();
    reset_parameters();
  }
  ConvImpl(std::int64_t in_channels,
           std::int64_t out_channels,
           std::array<std::int64_t, 2> kernel_size,
           std::array<std::int64_t, 2> stride = {1, 1},
           std::array<std::int64_t, 2> padding = {0, 0},
           std::array<std::int64_t, 2> dilation = {1, 1},
           std::int64_t groups = 1,
           bool bias = true,
           Config cfg = ::pluss::detail::nn::default_cfg_(),
           std::uint64_t seed = 0)
      : ConvImpl(ConvOptions{in_channels, out_channels, kernel_size, stride, padding, dilation, groups, bias, cfg, seed}) {}

  // A square kernel, stride and padding given once, as torch writes it: Conv2d(3, 16, 5) or Conv2d(3, 16, 3, 2, 1).
  ConvImpl(std::int64_t in_channels,
           std::int64_t out_channels,
           std::int64_t kernel,
           std::int64_t stride = 1,
           std::int64_t padding = 0)
      : ConvImpl(in_channels, out_channels, {kernel, kernel}, {stride, stride}, {padding, padding}) {}

  ConvImpl(std::int64_t in_channels, std::int64_t out_channels, std::int64_t kernel, const ConvArgs& args)
      : ConvImpl(ConvOptions{.in_channels = in_channels,
                             .out_channels = out_channels,
                             .kernel_size = {kernel, kernel},
                             .stride = {args.stride, args.stride},
                             .padding = {args.padding, args.padding},
                             .dilation = {args.dilation, args.dilation},
                             .groups = args.groups,
                             .bias = args.bias,
                             .same = args.same}) {}

  // Re-randomizes weight/bias values in place. Never reassigns weight_/
  // bias_, so it's safe to call any number of times after construction --
  // registration and tracks_slope_ (set once, in register_parameters_())
  // are never disturbed.
  void reset_parameters() {
    detail::reset_kernel_(weight_, bias_, ::pluss::detail::nn::floating_cfg_(options_.cfg), options_.seed);
  }

  Series forward(const Series& input) const {
    if (options_.same) {
      return pluss::ai::conv2d(input, weight_, bias_, pluss::ai::same_padding, options_.stride, options_.dilation,
                               options_.groups);
    }
    return pluss::ai::conv(input, weight_, bias_, options_.stride, options_.padding, options_.dilation, options_.groups);
  }

  Series operator()(const Series& input) const { return forward(input); }
  ConvImpl* operator->() noexcept { return this; }
  const ConvImpl* operator->() const noexcept { return this; }

  Series& weight() noexcept { return weight_; }
  const Series& weight() const noexcept { return weight_; }
  Series& bias() noexcept { return bias_; }
  const Series& bias() const noexcept { return bias_; }
  ConvOptions& options() noexcept { return options_; }
  const ConvOptions& options() const noexcept { return options_; }

private:
  void register_parameters_() {
    this->clear_parameter_records_();
    PLUSS_CHECK(options_.kernel_size[0] > 0 && options_.kernel_size[1] > 0,
                "pluss::ai::nn::Conv: kernel_size values must be > 0");
    PLUSS_CHECK(options_.stride[0] > 0 && options_.stride[1] > 0,
                "pluss::ai::nn::Conv: stride values must be > 0");
    PLUSS_CHECK(options_.padding[0] >= 0 && options_.padding[1] >= 0,
                "pluss::ai::nn::Conv: padding values must be >= 0");
    PLUSS_CHECK(options_.dilation[0] > 0 && options_.dilation[1] > 0,
                "pluss::ai::nn::Conv: dilation values must be > 0");
    PLUSS_CHECK(options_.groups > 0, "pluss::ai::nn::Conv: groups must be > 0");
    PLUSS_CHECK(!options_.same || (options_.padding[0] == 0 && options_.padding[1] == 0),
                "pluss::ai::nn::Conv: same chooses the padding itself");
    PLUSS_CHECK(options_.in_channels % options_.groups == 0, "pluss::ai::nn::Conv: in_channels must be divisible by groups");
    const Config cfg = ::pluss::detail::nn::floating_cfg_(options_.cfg);
    const std::int64_t group_in = options_.in_channels / options_.groups;
    weight_ = pluss::series::empty(
        {options_.out_channels, group_in, options_.kernel_size[0], options_.kernel_size[1]}, cfg.dtype, cfg.platform);
    this->parameter_record("weight", weight_);
    if (options_.bias) {
      bias_ = pluss::series::empty({options_.out_channels}, cfg.dtype, cfg.platform);
      this->parameter_record("bias", bias_);
    }
  }

  void on_platform_changed_(Platform platform) override { options_.cfg = options_.cfg.with_platform(platform); }
  void on_dtype_changed_(ScalarType dtype) override { options_.cfg = options_.cfg.with_dtype(dtype); }

  ConvOptions options_;
  Series weight_ = pluss::series::undefined();
  Series bias_ = pluss::series::undefined();
};

using Conv2dOptions = ConvOptions;
class Conv : public ModuleHolder<ConvImpl> {
public:
  using ModuleHolder<ConvImpl>::ModuleHolder;
  using Impl [[maybe_unused]] = ConvImpl;
  // Named here so that the braces of {.padding = 1} have a type to fill.
  Conv(std::int64_t in_channels, std::int64_t out_channels, std::int64_t kernel, const ConvArgs& args)
      : ModuleHolder<ConvImpl>(std::in_place, in_channels, out_channels, kernel, args) {}
};
using Conv2d = Conv;
using ConvNdOptions = ConvOptions;
using ConvNd = Conv;

} // namespace pluss::ai::nn
