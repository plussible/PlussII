#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).mad().to_dbl());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
