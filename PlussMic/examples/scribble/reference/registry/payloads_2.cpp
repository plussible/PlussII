#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    const auto payloads = data.payloads();
    std::cout << std::get<0>(payloads).size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "payloads: " << e.message() << "\n";
  }
  return 0;
}
