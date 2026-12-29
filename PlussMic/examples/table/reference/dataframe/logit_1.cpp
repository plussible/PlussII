#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({0.1, 0.5, 0.9}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c"}))},
  });
  out.writeln(data.logit());
  return 0;
}
