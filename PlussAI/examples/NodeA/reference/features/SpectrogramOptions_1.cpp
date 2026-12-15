#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::SpectrogramOptions o;
  std::cout << "n_fft " << o.n_fft << ", win_length " << o.win_length << ", hop_length " << o.hop_length << "\n";
  std::cout << "pad " << o.pad << ", power " << *o.power << ", center " << o.center << "\n";
  std::cout << "Hann " << (o.window == sonic::Window::Hann) << ", unscaled " << (o.normalize == sonic::Normalize::None)
            << ", reflected " << (o.edges == sonic::EdgeMode::Reflect) << "\n";
}
