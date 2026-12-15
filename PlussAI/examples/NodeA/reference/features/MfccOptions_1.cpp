#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::MfccOptions o;
  std::cout << o.n_mfcc << " coefficients, natural log " << o.log_mels << ", orthonormal " << o.ortho << "\n";
}
