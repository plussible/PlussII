#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::ResampleOptions defaults;
  std::cout << "filter_width " << defaults.filter_width << "\n";
  std::cout << "rolloff " << defaults.rolloff << "\n";
}
