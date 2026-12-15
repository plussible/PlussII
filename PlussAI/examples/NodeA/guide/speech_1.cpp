#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// Three recordings of a low hum and three of a high whistle, one folder each, of slightly different pitch.
void make_sounds() {
  for (const auto& [name, hertz] : {std::pair{"hum", 200.0}, std::pair{"whistle", 2500.0}}) {
    std::filesystem::create_directories(std::string("sounds/") + name);
    for (int i = 0; i < 3; ++i) {
      sonic::save(std::string("sounds/") + name + "/" + std::to_string(i) + ".wav",
                  tone(hertz * (1.0 + 0.03 * i), 4000).reshape({1, 4000}), 8000);
    }
  }
}

int main() {
  make_sounds();
  const sonic::AudioFolder folder("sounds", {.samples = 4000});

  std::cout << folder.size() << " clips, " << folder.classes().size() << " classes, " << folder.sample_rate() << " Hz\n";
  pluss::loader::DataLoader loader(folder, {.batch_size = 4, .shuffle = true, .seed = 2});
  for (const auto& batch : loader) {
    std::cout << "clips " << shape(batch.at(0)) << " labels " << shape(batch.at(1)) << "\n";
  }
}
