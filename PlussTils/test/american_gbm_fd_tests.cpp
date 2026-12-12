#define main american_gbm_fd_example_main
#include "../docs/ask/algorithms/american_gbm_fd.cpp"
#undef main

#include <cmath>
#include <iostream>

int main() {
  const Inputs put{false, 100.0, 100.0, 0.05, 0.0, 0.2, 1.0, 300.0, 200, 200};
  const double american_put = price_fd(put, true);
  const double european_put = price_fd(put, false);
  const Inputs call{true, 100.0, 100.0, 0.05, 0.0, 0.2, 1.0, 300.0, 200, 200};
  const double american_call = price_fd(call, true);
  const double european_call = price_fd(call, false);
  if (!std::isfinite(american_put) || !std::isfinite(european_put) ||
      !std::isfinite(american_call) || !std::isfinite(european_call) ||
      std::abs(american_put - 6.09) > 0.20 ||
      std::abs(european_put - 5.57) > 0.20 ||
      std::abs(european_call - 10.45) > 0.20 ||
      american_put < european_put ||
      std::abs(american_call - european_call) > 0.05) {
    std::cerr << "finite-difference contract: numerical checks failed\n";
    return 1;
  }
  std::cout << "American put = " << american_put << ", European put = " << european_put
            << ", American call = " << american_call << ", European call = " << european_call << '\n';
  std::cout << "finite-difference contract: passed\n";
}
