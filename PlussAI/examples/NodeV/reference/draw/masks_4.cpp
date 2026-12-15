#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A mask of 4 x 6 pixels with three separate objects (two of them touch at a corner).
pluss::Series blobs() {
  return pluss::make_series({1, 1, 0, 0, 0, 0,
                             1, 1, 0, 0, 1, 1,
                             0, 0, 0, 0, 1, 1,
                             0, 0, 1, 1, 0, 0}).reshape({4, 6}).to(pluss::ScalarType::UInt8);
}

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto canvas = pluss::series::zeros({3, 4, 6}, pluss::ScalarType::UInt8);
  attempt([&] { (void)insight::draw::masks(canvas, blobs()); });
  attempt([&] { (void)insight::draw::masks(canvas, pluss::series::zeros({2, 4, 6}, pluss::ScalarType::Bool), 0.5, {{255, 0, 0}}); });
}
