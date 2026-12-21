#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <limits>

// kept(frame): the original positions of the rows apply() admits.
int main() {
  namespace lymph = pluss::ai::lymph;
  namespace workflow = lymph::workflow;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const double nan_val = std::numeric_limits<double>::quiet_NaN();
  const DataFrame raw({
      {"income", Shelf(pluss::make_series({1.0, nan_val, 1.8, 2.2, nan_val, 4.2}, {6}, f64))},
      {"balance", Shelf(pluss::make_series({0.2, 0.4, 0.6, 0.9, 1.8, 2.1}, {6}, f64))},
  });

  workflow::Policy policy{};
  policy.reject({"income"});

  std::cout << "kept = " << policy.kept(raw) << "\n";
  std::cout << "rows admitted by apply = " << policy.apply(raw).ncases() << "\n";
  return 0;
}
