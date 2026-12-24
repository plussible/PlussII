#include <pluss/tils/niche.h>

int main() {
  pluss::tils::OutputEngine out;
  double total = 8.0;
  int count = 3;
  int width = 9, precision = 2;
  // The text before a colon in a placeholder is an expression of yours; the text after it is the format spec.
  out.writeln(out.format("{count} values, total {total:>8.1f}"));
  out.writeln(out.format("{total=}"));
  out.writeln(out.format("mean {total / count:{width}.{precision}f}"));
  out.writeln(out.format("{count > 2 ? \"many\" : \"few\"}"));
  return 0;
}
