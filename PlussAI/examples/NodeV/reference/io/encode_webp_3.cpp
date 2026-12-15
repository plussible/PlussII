#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // WebP stores colour: a grey image comes back with three equal channels.
  const auto grey = scene().slice(0, 0, 1);
  const auto back = insight::decode(insight::encode_webp(grey, 75, true));
  std::cout << shape(back) << ", channels equal " << (back.select(0, 0).equal(back.select(0, 2))) << "\n";
  std::cout << "as Gray " << shape(insight::decode(insight::encode_webp(grey, 75, true), insight::ImageReadMode::Gray)) << "\n";
}
