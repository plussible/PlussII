#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& response) {
    try {
      sonic::fft_convolve(pluss::make_series({1.0f, 2.0f}), response);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f}).to(pluss::ScalarType::Float64));
  attempt(pluss::make_series({1.0f}).to(pluss::ScalarType::Int32));
  attempt(pluss::Series{});
}
