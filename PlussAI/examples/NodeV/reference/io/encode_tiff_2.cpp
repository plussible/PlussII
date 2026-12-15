#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  // 16-bit and floating-point images are stored as they are, and read back with their type.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto real = picture().to(pluss::ScalarType::Float32) / 255.0f;
  const auto from_wide = insight::decode(insight::encode_tiff(wide));
  const auto from_real = insight::decode(insight::encode_tiff(real));
  std::cout << "UInt16: same values " << from_wide.equal(wide) << ", type kept " << (from_wide.scalar_type() == pluss::ScalarType::UInt16) << "\n";
  std::cout << "Float32: same values " << from_real.equal(real) << ", type kept " << (from_real.scalar_type() == pluss::ScalarType::Float32) << "\n";
}
