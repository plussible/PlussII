#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto signal = Shelf(pluss::make_series(wave));
  signal = signal.name("signal");
  Shelf bad;
  try {
    auto chart = bad.plot().act();
  } catch (const pluss::Error& e) {
    std::cout << "act: " << e.message() << "\n";
  }
  return 0;
}
