#pragma once

#include "../Module.h"
#include <pluss/ai/norm.h>

#include <utility>

namespace pluss::ai::nn {

struct BatchNormOptions {
  std::int64_t channels = 0;
  double eps = 1e-5;
  double momentum = 0.1;  // how far the running values move towards each training batch
  bool affine = true;     // a learned weight and bias per channel
  Config cfg = ::pluss::detail::nn::default_cfg_();
};

struct GroupNormOptions {
  std::int64_t groups = 1;
  std::int64_t channels = 0;
  double eps = 1e-5;
  bool affine = true;
  Config cfg = ::pluss::detail::nn::default_cfg_();
};

struct InstanceNormOptions {
  std::int64_t channels = 0;
  double eps = 1e-5;
  bool affine = false;
  Config cfg = ::pluss::detail::nn::default_cfg_();
};

// The learned weight and bias per channel the three norms share.
class PLUSS_API ChannelNormBase : public Module {
public:
  Series& weight() noexcept { return weight_; }
  const Series& weight() const noexcept { return weight_; }
  Series& bias() noexcept { return bias_; }
  const Series& bias() const noexcept { return bias_; }

protected:
  ChannelNormBase() : Module(true) {}

  void make_affine_(std::int64_t channels, const Config& cfg) {
    weight_ = pluss::series::ones({channels}, cfg);
    bias_ = pluss::series::zeros({channels}, cfg);
    this->parameter_record("weight", weight_);
    this->parameter_record("bias", bias_);
  }

  Series weight_ = pluss::series::undefined();
  Series bias_ = pluss::series::undefined();
};

// pluss::ai::batch_norm with its parameters and running statistics: train() uses and records each batch's statistics,
// eval() uses the recorded ones.
class PLUSS_API BatchNormImpl final : public ChannelNormBase {
public:
  explicit BatchNormImpl(BatchNormOptions options) : options_(std::move(options)) {
    PLUSS_CHECK(options_.channels > 0, "pluss::ai::nn::BatchNorm: channels must be > 0");
    const Config cfg = ::pluss::detail::nn::floating_cfg_(options_.cfg);
    if (options_.affine) make_affine_(options_.channels, cfg);
    running_mean_ = pluss::series::zeros({options_.channels}, cfg);
    running_var_ = pluss::series::ones({options_.channels}, cfg);
    this->buffer_record("running_mean", running_mean_);
    this->buffer_record("running_var", running_var_);
  }

  explicit BatchNormImpl(std::int64_t channels) : BatchNormImpl(BatchNormOptions{.channels = channels}) {}

  [[nodiscard]] Series forward(const Series& x) const {
    return pluss::ai::batch_norm(x, running_mean_, running_var_, weight_, bias_, this->is_training(), options_.momentum,
                                 options_.eps);
  }
  Series operator()(const Series& x) const { return forward(x); }
  BatchNormImpl* operator->() noexcept { return this; }
  const BatchNormImpl* operator->() const noexcept { return this; }

  const Series& running_mean() const noexcept { return running_mean_; }
  const Series& running_var() const noexcept { return running_var_; }
  BatchNormOptions& options() noexcept { return options_; }
  const BatchNormOptions& options() const noexcept { return options_; }

private:
  void on_platform_changed_(Platform platform) override { options_.cfg = options_.cfg.with_platform(platform); }
  void on_dtype_changed_(ScalarType dtype) override { options_.cfg = options_.cfg.with_dtype(dtype); }

  BatchNormOptions options_;
  mutable Series running_mean_ = pluss::series::undefined();  // training moves them during forward
  mutable Series running_var_ = pluss::series::undefined();
};
PLUSS_MODULE_IMPL(BatchNorm, BatchNormImpl);

class PLUSS_API GroupNormImpl final : public ChannelNormBase {
public:
  explicit GroupNormImpl(GroupNormOptions options) : options_(std::move(options)) {
    PLUSS_CHECK(options_.channels > 0 && options_.groups > 0 && options_.channels % options_.groups == 0,
                "pluss::ai::nn::GroupNorm: channels must divide evenly into groups");
    if (options_.affine) make_affine_(options_.channels, ::pluss::detail::nn::floating_cfg_(options_.cfg));
  }

  [[nodiscard]] Series forward(const Series& x) const {
    return pluss::ai::group_norm(x, options_.groups, weight_, bias_, options_.eps);
  }
  Series operator()(const Series& x) const { return forward(x); }
  GroupNormImpl* operator->() noexcept { return this; }
  const GroupNormImpl* operator->() const noexcept { return this; }

  GroupNormOptions& options() noexcept { return options_; }
  const GroupNormOptions& options() const noexcept { return options_; }

private:
  void on_platform_changed_(Platform platform) override { options_.cfg = options_.cfg.with_platform(platform); }
  void on_dtype_changed_(ScalarType dtype) override { options_.cfg = options_.cfg.with_dtype(dtype); }

  GroupNormOptions options_;
};
PLUSS_MODULE_IMPL(GroupNorm, GroupNormImpl);

class PLUSS_API InstanceNormImpl final : public ChannelNormBase {
public:
  explicit InstanceNormImpl(InstanceNormOptions options) : options_(std::move(options)) {
    PLUSS_CHECK(options_.channels > 0, "pluss::ai::nn::InstanceNorm: channels must be > 0");
    if (options_.affine) make_affine_(options_.channels, ::pluss::detail::nn::floating_cfg_(options_.cfg));
  }

  [[nodiscard]] Series forward(const Series& x) const {
    return pluss::ai::instance_norm(x, weight_, bias_, options_.eps);
  }
  Series operator()(const Series& x) const { return forward(x); }
  InstanceNormImpl* operator->() noexcept { return this; }
  const InstanceNormImpl* operator->() const noexcept { return this; }

  InstanceNormOptions& options() noexcept { return options_; }
  const InstanceNormOptions& options() const noexcept { return options_; }

private:
  void on_platform_changed_(Platform platform) override { options_.cfg = options_.cfg.with_platform(platform); }
  void on_dtype_changed_(ScalarType dtype) override { options_.cfg = options_.cfg.with_dtype(dtype); }

  InstanceNormOptions options_;
};
PLUSS_MODULE_IMPL(InstanceNorm, InstanceNormImpl);

} // namespace pluss::ai::nn
