#pragma once

#include "NNconvNd.h"
#include <pluss/ai/conv.h>

#include <array>
#include <utility>

namespace pluss::ai::nn {

struct ConvTransposeOptions {
  std::int64_t in_channels = 1;
  std::int64_t out_channels = 1;
  std::array<std::int64_t, 2> kernel_size{3, 3};
  std::array<std::int64_t, 2> stride{1, 1};
  std::array<std::int64_t, 2> padding{0, 0};
  std::array<std::int64_t, 2> output_padding{0, 0};  // extra rows and columns, fewer than the stride
  std::array<std::int64_t, 2> dilation{1, 1};
  std::int64_t groups = 1;
  bool bias = true;
  Config cfg = ::pluss::detail::nn::default_cfg_();
  std::uint64_t seed = 0;
};

// The settings of a square transposed convolution: ConvTranspose2d(32, 16, 2, {.stride = 2}) doubles height and width.
struct ConvTransposeArgs {
  std::int64_t stride = 1;
  std::int64_t padding = 0;
  std::int64_t output_padding = 0;
  std::int64_t dilation = 1;
  std::int64_t groups = 1;
  bool bias = true;
};

// pluss::ai::conv_transpose2d with its parameters: the weight is [in_channels, out_channels / groups, kh, kw].
class PLUSS_API ConvTransposeImpl final : public Module {
public:
  explicit ConvTransposeImpl(ConvTransposeOptions options) : Module(true), options_(std::move(options)) {
    PLUSS_CHECK(options_.kernel_size[0] > 0 && options_.kernel_size[1] > 0,
                "pluss::ai::nn::ConvTranspose: kernel_size values must be > 0");
    PLUSS_CHECK(options_.groups > 0 && options_.in_channels % options_.groups == 0 &&
                    options_.out_channels % options_.groups == 0,
                "pluss::ai::nn::ConvTranspose: channels must be divisible by groups");
    const Config cfg = ::pluss::detail::nn::floating_cfg_(options_.cfg);
    weight_ = pluss::series::empty({options_.in_channels, options_.out_channels / options_.groups,
                                    options_.kernel_size[0], options_.kernel_size[1]},
                                   cfg.dtype, cfg.platform);
    this->parameter_record("weight", weight_);
    if (options_.bias) {
      bias_ = pluss::series::empty({options_.out_channels}, cfg.dtype, cfg.platform);
      this->parameter_record("bias", bias_);
    }
    reset_parameters();
  }

  ConvTransposeImpl(std::int64_t in_channels, std::int64_t out_channels, std::int64_t kernel,
                    const ConvTransposeArgs& args = {})
      : ConvTransposeImpl(ConvTransposeOptions{.in_channels = in_channels,
                                               .out_channels = out_channels,
                                               .kernel_size = {kernel, kernel},
                                               .stride = {args.stride, args.stride},
                                               .padding = {args.padding, args.padding},
                                               .output_padding = {args.output_padding, args.output_padding},
                                               .dilation = {args.dilation, args.dilation},
                                               .groups = args.groups,
                                               .bias = args.bias}) {}

  // Re-randomizes weight and bias in place, as torch initializes them.
  void reset_parameters() {
    detail::reset_kernel_(weight_, bias_, ::pluss::detail::nn::floating_cfg_(options_.cfg), options_.seed);
  }

  Series forward(const Series& input) const {
    return pluss::ai::conv_transpose2d(input, weight_, bias_, options_.stride, options_.padding, options_.output_padding,
                                       options_.dilation, options_.groups);
  }
  Series operator()(const Series& input) const { return forward(input); }
  ConvTransposeImpl* operator->() noexcept { return this; }
  const ConvTransposeImpl* operator->() const noexcept { return this; }

  Series& weight() noexcept { return weight_; }
  const Series& weight() const noexcept { return weight_; }
  Series& bias() noexcept { return bias_; }
  const Series& bias() const noexcept { return bias_; }
  ConvTransposeOptions& options() noexcept { return options_; }
  const ConvTransposeOptions& options() const noexcept { return options_; }

private:
  void on_platform_changed_(Platform platform) override { options_.cfg = options_.cfg.with_platform(platform); }
  void on_dtype_changed_(ScalarType dtype) override { options_.cfg = options_.cfg.with_dtype(dtype); }

  ConvTransposeOptions options_;
  Series weight_ = pluss::series::undefined();
  Series bias_ = pluss::series::undefined();
};

using ConvTranspose2dOptions = ConvTransposeOptions;
class ConvTranspose : public ModuleHolder<ConvTransposeImpl> {
public:
  using ModuleHolder<ConvTransposeImpl>::ModuleHolder;
  using Impl [[maybe_unused]] = ConvTransposeImpl;
  ConvTranspose(std::int64_t in_channels, std::int64_t out_channels, std::int64_t kernel, const ConvTransposeArgs& args)
      : ModuleHolder<ConvTransposeImpl>(std::in_place, in_channels, out_channels, kernel, args) {}
};
using ConvTranspose2d = ConvTranspose;

} // namespace pluss::ai::nn
