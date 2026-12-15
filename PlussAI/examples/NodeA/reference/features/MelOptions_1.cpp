#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MelOptions o;
  std::cout << o.n_mels << " bands, f_min " << o.f_min << ", f_max " << o.f_max << "\n";
  std::cout << "Htk " << (o.scale == sonic::MelScale::Htk) << ", no norm " << (o.norm == sonic::MelNorm::None) << "\n";
}
