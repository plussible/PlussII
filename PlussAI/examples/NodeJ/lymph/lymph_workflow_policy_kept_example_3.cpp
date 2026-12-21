#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>

// An empty policy keeps every row; a policy naming a missing column is refused.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const DataFrame raw({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0}, {3}, f64))},
  });

  std::cout << "empty policy keeps = " << workflow::Policy{}.kept(raw) << "\n";

  workflow::Policy strict{};
  strict.require({"b"});
  try {
    (void)strict.kept(raw);
  } catch (const pluss::Error& e) {
    std::cout << "error: " << e.message() << "\n";
  }
  return 0;
}
