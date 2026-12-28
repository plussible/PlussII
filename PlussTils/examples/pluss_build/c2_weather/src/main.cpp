#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <convert/temperature.h>

int main() {
  const auto celsius = pluss::make_series({12.0, 15.5, 14.0, 13.5});
  double total = 0.0;
  for (const double c : celsius.items<double>()) total += weather::fahrenheit(c);
  pluss::tils::println("mean: {} F", total / static_cast<double>(celsius.numel()));
}
