#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Pictures to denoise: the clean ones are the targets and the model's input is made by adding noise as each is read.
  std::filesystem::create_directories("clean");
  insight::save("clean/1.png", scene());
  const auto noisy = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) {
    return (target + pluss::series::randn(target.sizes()) * 0.1f).clamp(0.0, 1.0);
  });

  pluss::rng_seed(2);
  const auto sample = noisy.get(0);
  const auto input = sample.at(0).squeeze(0);
  const auto target = sample.at(1).squeeze(0);
  std::cout << shape(input) << " " << shape(target) << "\n";

  // How far the noisy input is from the clean picture: the floor a denoising model has to beat.
  std::cout << "psnr of the input " << values(insight::psnr(input, target)) << " dB, ssim " << values(insight::ssim(input, target)) << "\n";

  // Reading again draws fresh noise.
  std::cout << "second read differs: " << std::boolalpha << !noisy.get(0).at(0).equal(sample.at(0)) << "\n";
}
