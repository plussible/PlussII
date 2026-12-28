#include <pluss/pluss.h>
#include <pluss/tils.h>

#include "tally.h"

int main() {
  const auto hours = pluss::make_series({2.0, 3.5, 1.0, 4.5});
  pluss::tils::println("{} entries, {} hours", hours.numel(), total_hours(hours));
}
