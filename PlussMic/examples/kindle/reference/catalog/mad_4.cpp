#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"name", Stream(pluss::make_note({"a", "b"}))},
  });
  try {
    out.writeln(data.mad());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
