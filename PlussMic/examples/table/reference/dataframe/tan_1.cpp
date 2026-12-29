#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({0.0, 0.7853981633974483, -0.7853981633974483}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c"}))},
  });
  out.writeln(data.tan());
  return 0;
}
