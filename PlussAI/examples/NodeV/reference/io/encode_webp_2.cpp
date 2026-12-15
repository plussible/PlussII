#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// How many bytes a file takes.
std::int64_t bytes_of(const pluss::Series& file) { return file.size(0); }

int main() {
  // Lossless keeps every value; quality then only affects the effort spent on size.
  const auto file = insight::encode_webp(scene(), 75, true);
  std::cout << bytes_of(file) << " bytes, same values " << insight::decode(file).equal(scene()) << "\n";
  const auto lossy = insight::encode_webp(scene(), 75, false);
  std::cout << bytes_of(lossy) << " bytes, same values " << insight::decode(lossy).equal(scene()) << "\n";
  for (const int quality : {10, 100}) {
    const auto file = insight::encode_webp(scene(), quality, true);
    std::cout << "lossless, quality " << quality << ": " << bytes_of(file) << " bytes, same values " << insight::decode(file).equal(scene()) << "\n";
  }
}
