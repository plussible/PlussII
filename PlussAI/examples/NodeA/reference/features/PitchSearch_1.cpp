#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::PitchSearch s;
  std::cout << s.frame_seconds << " s frames, median of " << s.smoothing << ", " << s.low_hz << " to " << s.high_hz << " Hz\n";
}
