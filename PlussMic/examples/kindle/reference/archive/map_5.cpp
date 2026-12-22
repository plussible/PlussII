#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
