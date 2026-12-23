#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  auto array = df.contingency("city", "channel")
                 .share()
                 .to_array()
                 .to(pluss::codem::Platform::CPU)
                 .contiguous();

  const auto* raw = reinterpret_cast<const double*>(array.raw_data());
  for (std::int64_t i = 0; i < array.numel(); ++i) {
    std::cout << raw[i] << " ";
  }
  std::cout << "\n";
  return 0;
}
