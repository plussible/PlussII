#pragma once

// Pooling over [N,C,H,W] and flattening, as layers a Schedule can hold.

#include "../Module.h"
#include <pluss/ai/pooling.h>

#include <array>
#include <cstdint>
#include <utility>

namespace pluss::ai::nn {

using PoolOptions = ::pluss::ai::PoolOptions;

class PLUSS_API MaxPool2dImpl final : public Module {
public:
  explicit MaxPool2dImpl(PoolOptions options) : options_(std::move(options)) {}
  explicit MaxPool2dImpl(std::int64_t kernel = 2) { options_.kernel = {kernel, kernel}; }

  Series forward(const Series& input) const { return ::pluss::ai::max_pool2d(input, options_); }
  Series operator()(const Series& input) const { return forward(input); }
  MaxPool2dImpl* operator->() noexcept { return this; }
  const MaxPool2dImpl* operator->() const noexcept { return this; }
  PoolOptions& options() noexcept { return options_; }
  const PoolOptions& options() const noexcept { return options_; }

private:
  PoolOptions options_{};
};
PLUSS_MODULE(MaxPool2d);

class PLUSS_API AvgPool2dImpl final : public Module {
public:
  explicit AvgPool2dImpl(PoolOptions options) : options_(std::move(options)) {}
  explicit AvgPool2dImpl(std::int64_t kernel = 2) { options_.kernel = {kernel, kernel}; }

  Series forward(const Series& input) const { return ::pluss::ai::avg_pool2d(input, options_); }
  Series operator()(const Series& input) const { return forward(input); }
  AvgPool2dImpl* operator->() noexcept { return this; }
  const AvgPool2dImpl* operator->() const noexcept { return this; }
  PoolOptions& options() noexcept { return options_; }
  const PoolOptions& options() const noexcept { return options_; }

private:
  PoolOptions options_{};
};
PLUSS_MODULE(AvgPool2d);

// Averages each channel down to size x size, whatever the input's height and width.
class PLUSS_API AdaptiveAvgPool2dImpl final : public Module {
public:
  explicit AdaptiveAvgPool2dImpl(std::int64_t size = 1) : size_{size, size} {}
  explicit AdaptiveAvgPool2dImpl(std::array<std::int64_t, 2> size) : size_(size) {}

  Series forward(const Series& input) const {
    return ::pluss::ai::adaptive_pool2d(input, size_, ::pluss::ai::PoolKind::Average);
  }
  Series operator()(const Series& input) const { return forward(input); }
  AdaptiveAvgPool2dImpl* operator->() noexcept { return this; }
  const AdaptiveAvgPool2dImpl* operator->() const noexcept { return this; }

private:
  std::array<std::int64_t, 2> size_;
};
PLUSS_MODULE(AdaptiveAvgPool2d);

// The largest value of each size x size part, whatever the input's height and width.
class PLUSS_API AdaptiveMaxPool2dImpl final : public Module {
public:
  explicit AdaptiveMaxPool2dImpl(std::int64_t size = 1) : size_{size, size} {}
  explicit AdaptiveMaxPool2dImpl(std::array<std::int64_t, 2> size) : size_(size) {}

  Series forward(const Series& input) const {
    return ::pluss::ai::adaptive_pool2d(input, size_, ::pluss::ai::PoolKind::Max);
  }
  Series operator()(const Series& input) const { return forward(input); }
  AdaptiveMaxPool2dImpl* operator->() noexcept { return this; }
  const AdaptiveMaxPool2dImpl* operator->() const noexcept { return this; }

private:
  std::array<std::int64_t, 2> size_;
};
PLUSS_MODULE(AdaptiveMaxPool2d);

// Joins the dimensions from `first` to the last into one: [N,C,H,W] becomes [N, C*H*W].
class PLUSS_API FlattenImpl final : public Module {
public:
  explicit FlattenImpl(std::int64_t first = 1) : first_(first) {}

  Series forward(const Series& input) const { return input.flatten(first_, -1); }
  Series operator()(const Series& input) const { return forward(input); }
  FlattenImpl* operator->() noexcept { return this; }
  const FlattenImpl* operator->() const noexcept { return this; }

private:
  std::int64_t first_;
};
PLUSS_MODULE(Flatten);

}  // namespace pluss::ai::nn
