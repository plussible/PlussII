#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::PitchOptions defaults;
  std::cout << defaults.bins_per_octave << " " << defaults.n_fft << " " << defaults.win_length << " "
            << defaults.hop_length << "\n";
}
