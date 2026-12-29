#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"name", Shelf(pluss::make_note({"a", "b"}))},
  });
  try {
    out.writeln(data.mad());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
