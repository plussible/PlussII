#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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
  // A model wants Float32 in 0 to 1 and values centred on 0.
  const auto image = scene();
  const auto unit = insight::to_dtype(image, pluss::ScalarType::Float32, true);
  std::cout << "UInt8 range 0 to " << values(image.max()) << ", Float32 range " << values(unit.min()) << " to " << values(unit.max()) << "\n";

  // (value - mean) / std, channel by channel: 0.5 and 0.5 map 0..1 onto -1..1.
  const auto input = insight::normalize(unit, {0.5, 0.5, 0.5}, {0.5, 0.5, 0.5});
  std::cout << "normalized range " << values(input.min()) << " to " << values(input.max()) << "\n";

  // A batch has a leading dimension.
  const auto batch = input.unsqueeze(0);
  std::cout << shape(batch) << "\n";

  // And back to a picture you can save.
  const auto back = insight::to_dtype(input * 0.5f + 0.5f, pluss::ScalarType::UInt8, true);
  std::cout << "round trip identical: " << std::boolalpha << back.equal(image) << ", differs by at most " << values((back.to(pluss::ScalarType::Float32) - image.to(pluss::ScalarType::Float32)).abs().max()) << "\n";
}
