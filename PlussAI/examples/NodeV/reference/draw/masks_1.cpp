#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // One segmentation mask over a picture, at the default opacity of 0.6: the pixel at the top left, on black.
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  const auto objects = insight::ops::connected_components(blobs());
  const auto masks = objects.eq(1).unsqueeze(0);
  const auto out = insight::draw::masks(canvas, masks);
  std::cout << values(out.select(2, 0).select(1, 0)) << " covered, " << values(out.select(2, 5).select(1, 0)) << " not\n";
}
