#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  const auto packed = pluss::make_series({0.0f, 1.0f, 1.0f, 3.0f, 3.0f}).reshape({1, 5});
  attempt([&] { (void)insight::split_objects(packed.slice(1, 0, 4), pluss::make_series({1}).to(pluss::ScalarType::Int64)); });
  attempt([&] { (void)insight::split_objects(packed, pluss::make_series({2}).to(pluss::ScalarType::Int64)); });
  attempt([&] { (void)insight::split_objects(packed, pluss::make_series({0}).to(pluss::ScalarType::Int64)); });
}
