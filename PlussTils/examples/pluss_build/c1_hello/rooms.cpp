#include <pluss/pluss.h>
#include <pluss/tils.h>

#include "area.h"

int main() {
  const auto sides = pluss::make_series({3.0, 4.0, 2.5});
  double total = 0.0;
  for (const double side : sides.items<double>()) total += room_area(side);
  pluss::tils::println("{} rooms, {} square metres", sides.numel(), total);
}
