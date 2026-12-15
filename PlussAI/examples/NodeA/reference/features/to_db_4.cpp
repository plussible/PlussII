#include <pluss/ai/sonic.h>

#include <iostream>
#include <optional>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, double power, double floor, std::optional<double> top_db) {
    try {
      sonic::to_db(x, power, 1.0, floor, top_db);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f}), 3.0, 1e-10, std::nullopt);
  attempt(pluss::make_series({1.0f}), 2.0, 0.0, std::nullopt);
  attempt(pluss::make_series({1.0f}), 2.0, 1e-10, -1.0);
  attempt(pluss::make_series({1.0f}), 2.0, 1e-10, 30.0);
  attempt(pluss::make_series({1}), 2.0, 1e-10, std::nullopt);
}
