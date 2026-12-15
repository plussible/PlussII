#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // 16-bit PNG and TIFF files give UInt16, floating-point TIFF files Float32; everything else UInt8.
  const auto wide = (picture().to(pluss::ScalarType::UInt16) * 257).to(pluss::ScalarType::UInt16);
  const auto real = picture().to(pluss::ScalarType::Float32) / 255.0f;
  const auto from_png = insight::decode(insight::encode_png(wide));
  const auto from_tiff = insight::decode(insight::encode_tiff(real));
  std::cout << "16-bit PNG: UInt16 " << (from_png.scalar_type() == pluss::ScalarType::UInt16) << ", highest "
            << values(from_png.max()) << "\n";
  std::cout << "float TIFF: Float32 " << (from_tiff.scalar_type() == pluss::ScalarType::Float32) << ", same values "
            << from_tiff.equal(real) << "\n";
  std::cout << "PNG:        UInt8 " << (insight::decode(insight::encode_png(picture())).scalar_type() == pluss::ScalarType::UInt8) << "\n";
}
