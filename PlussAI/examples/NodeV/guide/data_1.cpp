#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Two classes of pictures in folders: the red square is "marked", the plain ground is "plain".
  std::filesystem::create_directories("photos/marked");
  std::filesystem::create_directories("photos/plain");
  for (int i = 1; i <= 3; ++i) {
    insight::save("photos/marked/" + std::to_string(i) + ".png", scene());
    insight::save("photos/plain/" + std::to_string(i) + ".png", scene().mul(0).add(60 * i).to(pluss::ScalarType::UInt8));
  }

  // The pictures are 48 x 64; a transform brings every one to 24 x 32 so that they batch.
  const insight::ImageFolder folder("photos", {.transform = [](const pluss::Series& picture) { return insight::resize(picture, {24, 32}); }});
  std::cout << folder.size() << " pictures, classes";
  for (const auto& name : folder.classes()) std::cout << " " << name;
  std::cout << "\n";

  pluss::loader::DataLoader loader(folder, {.batch_size = 4, .shuffle = true, .seed = 3});
  for (const auto& batch : loader) std::cout << "batch " << shape(batch.at(0)) << " classes " << values(batch.at(1)) << "\n";
}
