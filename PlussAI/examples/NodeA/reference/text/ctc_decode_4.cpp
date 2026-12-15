#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& scores, const pluss::Series& lengths) {
    try {
      sonic::ctc_decode(scores, lengths);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::series::zeros({4, 3}), {});
  attempt(pluss::series::zeros({2, 4, 3}), pluss::make_series({4}));
}
