#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::FadeOptions o;
  std::cout << o.in_samples << " in, " << o.out_samples << " out, linear " << (o.shape == sonic::FadeShape::Linear) << "\n";
}
