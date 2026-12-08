#include "pluss/ai/ice/models/vision/vit.h"

#include "pluss/tils.h"

#include <cmath>
#include <string>
#include <vector>

namespace pluss::ai::ice::models {
namespace {

namespace nn = ::pluss::nn;

constexpr double kPositionSpread = 0.02;   // standard deviation of the position vectors at the start
constexpr double kNormEpsilon = 1e-6;      // as torchvision's ViT has it, not the 1e-5 of other layers
constexpr double kSmallBiasSpread = 1e-6;  // likewise for the biases between attentions

void fill_normal(Series& values, double spread) {
  values.copy_(pluss::series::randn(values.sizes(), values.scalar_type(), ::pluss::tils::next_rng_seed()).mul(spread));
}

// Xavier's uniform start, as torchvision gives the layers between attentions.
void start_between(nn::Fusion& layer) {
  auto& weight = layer->weight();
  const double limit = std::sqrt(6.0 / static_cast<double>(weight.size(0) + weight.size(1)));
  weight.copy_(pluss::series::rand(weight.sizes(), weight.scalar_type(), ::pluss::tils::next_rng_seed())
                   .mul(2.0 * limit)
                   .sub(limit));
  fill_normal(layer->bias(), kSmallBiasSpread);
}

nn::TransformerEncoderOptions encoder_options(const VisionTransformerOptions& options) {
  return {.d_model = options.width,
          .nhead = options.heads,
          .num_layers = options.depth,
          .dim_feedforward = options.mlp,
          .dropout = options.dropout,
          .activation = nn::TransformerActivation::GELU,
          .layer_norm_eps = kNormEpsilon,
          .batch_first = true,
          .norm_first = true};
}

}  // namespace

struct VisionTransformer::Net final : nn::Module {
  explicit Net(const VisionTransformerOptions& options)
      : Module(true),
        patches(options.channels, options.width, options.patch, nn::ConvArgs{.stride = options.patch}),
        encoder(encoder_options(options)),
        drop(options.dropout),
        head(options.width, options.classes) {
    const std::int64_t side = options.image / options.patch;
    const auto start = patches->weight().scalar_type();
    class_token = pluss::series::zeros({1, 1, options.width}, start);
    positions = pluss::series::zeros({1, 1 + side * side, options.width}, start);
    {
      const DisableGrad no_grad;
      const double inputs = static_cast<double>(options.channels * options.patch * options.patch);
      fill_normal(patches->weight(), std::sqrt(1.0 / inputs));
      patches->bias().zero_();
      fill_normal(positions, kPositionSpread);
      for (std::size_t i = 0; i < encoder->depth(); ++i) {
        start_between(encoder->layer(i)->linear1());
        start_between(encoder->layer(i)->linear2());
      }
      head->weight().zero_();
      head->bias().zero_();
    }
    parameter_record("class_token", class_token);
    parameter_record("positions", positions);
    module_record("patches", patches);
    module_record("encoder", encoder);
    module_record("head", head);
  }

  [[nodiscard]] Series features(const Series& x) const {
    const Series grid = patches->forward(x);  // [N, width, side, side]
    const std::int64_t count = grid.size(0), width = grid.size(1);
    const Series sequence = grid.reshape({count, width, -1}).transpose(1, 2);
    const Series first = class_token.expand({count, 1, width});
    const Series all = pluss::series::unite(std::vector<Series>{first, sequence}, 1);
    return encoder->forward(drop->forward(all + positions));
  }

  nn::Conv2d patches;
  nn::TransformerEncoder encoder;
  mutable nn::Dropout drop;
  nn::Fusion head;
  Series class_token, positions;
};

VisionTransformer::VisionTransformer(VisionTransformerOptions options) : options_(options) {
  PLUSS_CHECK(options_.classes > 0 && options_.channels > 0 && options_.patch > 0 && options_.depth > 0 &&
                  options_.width > 0 && options_.heads > 0 && options_.mlp > 0,
              "pluss::ai::ice::models::VisionTransformer: every size must be positive");
  PLUSS_CHECK(options_.image >= options_.patch && options_.image % options_.patch == 0,
              "pluss::ai::ice::models::VisionTransformer: image must divide by patch");
  PLUSS_CHECK(options_.width % options_.heads == 0,
              "pluss::ai::ice::models::VisionTransformer: width must divide by heads");
  net_ = std::make_shared<Net>(options_);
  register_module(*net_);
}

Series VisionTransformer::features(const Series& x) const {
  PLUSS_CHECK(x.dim() == 4 && x.size(1) == options_.channels && x.size(2) == options_.image &&
                  x.size(3) == options_.image,
              "pluss::ai::ice::models::VisionTransformer: expected [N, " + std::to_string(options_.channels) + ", " +
                  std::to_string(options_.image) + ", " + std::to_string(options_.image) + "]");
  return static_cast<const Net&>(*net_).features(x);
}

Series VisionTransformer::forward(const Series& x) const {
  return static_cast<const Net&>(*net_).head->forward(features(x).select(1, 0));
}

}  // namespace pluss::ai::ice::models
