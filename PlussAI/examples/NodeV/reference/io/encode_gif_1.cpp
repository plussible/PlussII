#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // One picture. A GIF holds at most 256 colours; this one has few, so nothing changes.
  const auto flat = pluss::series::full({3, 8, 8}, 200.0, pluss::ScalarType::UInt8);
  const auto back = insight::decode(insight::encode_gif(flat));
  std::cout << shape(back) << ", same values " << back.equal(flat) << "\n";
  std::cout << "a different delay changes the file: " << !insight::encode_gif(flat, 50).equal(insight::encode_gif(flat, 100)) << "\n";
}
