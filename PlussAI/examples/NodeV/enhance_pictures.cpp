// Enhancement: from a small noisy picture, make the clean picture twice its size. That is denoising and
// super-resolution at once. The pairs are made from clean pictures as they are read, Ice trains the model, the last
// layer rearranges channels into pixels, and PSNR and SSIM say how close the result is to the truth.
#include <pluss/ai/ice/insight.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include <filesystem>
#include <iostream>
#include <random>
#include <string>

namespace ice = pluss::ai::ice;
namespace nn = pluss::nn;
namespace insight = pluss::ai::insight;
namespace draw = pluss::ai::insight::draw;
using pluss::Series;

namespace {

constexpr std::int64_t kSide = 64;     // the clean pictures; the inputs are half this
constexpr double kNoise = 0.08;        // standard deviation, pixels running from 0 to 1

// Clean pictures of circles and lines. Your own pictures would simply be a folder of them.
void write_pictures(const std::string& folder, int count, unsigned seed) {
  std::filesystem::create_directories(folder);
  std::mt19937 random(seed);
  std::uniform_real_distribution<double> place(0.0, kSide), radius(5.0, 18.0), shade(0.35, 1.0);
  for (int i = 0; i < count; ++i) {
    Series picture = pluss::series::zeros({1, kSide, kSide}, pluss::ScalarType::Float32);
    picture = draw::ellipse(picture, {place(random), place(random)}, radius(random), radius(random),
                            {.color = {shade(random)}});
    picture = draw::line(picture, {{place(random), place(random)}, {place(random), place(random)}},
                         {.color = {shade(random)}, .width = 3});
    insight::save(folder + "/" + std::to_string(i) + ".png",
                 insight::to_dtype(picture, pluss::ScalarType::UInt8, true));
  }
}

// What the model is given: the picture at half its size, with noise on it.
Series spoil(const Series& clean) {
  const Series small = insight::resize(clean, {kSide / 2, kSide / 2});
  return (small + pluss::series::randn(small.sizes(), small.scalar_type()) * kNoise).clamp(0.0, 1.0);
}

void report(const std::string& what, const Series& pictures, const Series& truth) {
  std::cout << what << ": PSNR " << insight::psnr(pictures, truth).mean().item<float>() << " dB, SSIM "
            << insight::ssim(pictures, truth).mean().item<float>() << "\n";
}

}  // namespace

int main() {
  pluss::rng_seed(7);
  write_pictures("enhance_data/train", 600, 1);
  write_pictures("enhance_data/valid", 100, 2);

  const insight::PairedOptions options{.mode = insight::ImageReadMode::Gray};
  const auto train = insight::PairedFolder::spoiled("enhance_data/train", spoil, options);
  const auto valid = insight::PairedFolder::spoiled("enhance_data/valid", spoil, options);

  // Convolutions at the small size, then four channels per pixel become two by two pixels.
  ice::Outline model(nn::Conv2d(1, 32, 5, {.padding = 2}), nn::ReLU(), nn::Conv2d(32, 32, 3, {.padding = 1}),
                     nn::ReLU(), nn::Conv2d(32, 32, 3, {.padding = 1}), nn::ReLU(),
                     nn::Conv2d(32, 4, 3, {.padding = 1}), nn::PixelShuffle(2));
  model.learn(train, valid,
              {.batch_size = 16,
               .learning_rate = 0.003,
               .loss = ice::LossKind::MSE,
               .progress = {.verbose = true},
               .execution = {.max_epochs = 10, .platform = ice::TrainPlatform::Auto}});

  // Judge it on one fixed batch of validation pictures, beside plain enlarging of the same inputs.
  std::vector<Series> inputs, truths;
  for (std::int64_t i = 0; i < valid.size(); ++i) {
    const auto sample = valid.get(i);
    inputs.push_back(sample.fields[0]);
    truths.push_back(sample.fields[1]);
  }
  const Series input = pluss::series::unite(inputs, 0);
  const Series truth = pluss::series::unite(truths, 0);
  const Series enlarged = insight::resize(input, {kSide, kSide});
  const Series restored = model.infer(input).to(pluss::pCPU).clamp(0.0, 1.0);
  report("enlarged only", enlarged, truth);
  report("restored     ", restored, truth);

  // The first four, one row each of: input enlarged, result, truth.
  const Series rows = pluss::series::unite(
      std::vector<Series>{enlarged.slice(0, 0, 4), restored.slice(0, 0, 4), truth.slice(0, 0, 4)}, 0);
  insight::save("enhanced.png", insight::to_dtype(draw::grid(rows, 4, 2, 1.0), pluss::ScalarType::UInt8, true));
}
