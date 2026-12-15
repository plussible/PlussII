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
  // Class numbers follow sorted names, not the order the folders were made in.
  std::filesystem::create_directories("zoo/zebra");
  std::filesystem::create_directories("zoo/ant");
  insight::save("zoo/zebra/1.png", scene());
  insight::save("zoo/ant/1.png", scene().mul(0).to(pluss::ScalarType::UInt8));
  const insight::ImageFolder zoo("zoo");
  for (const auto& name : zoo.classes()) std::cout << name << " ";
  std::cout << "\nfirst file " << zoo.files()[0] << " is class " << values(zoo.get(0).at(1)) << "\n";

  // Pictures of different sizes cannot join one batch.
  std::filesystem::create_directories("mixed/a");
  insight::save("mixed/a/1.png", scene());
  insight::save("mixed/a/2.png", insight::resize(scene(), {24, 32}));
  const insight::ImageFolder mixed("mixed");
  try {
    pluss::loader::DataLoader loader(mixed, {.batch_size = 2});
    for (const auto& batch : loader) std::cout << shape(batch.at(0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "refused: " << e.message() << "\n";
  }
}
