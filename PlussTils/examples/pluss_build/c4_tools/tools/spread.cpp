#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <tools/readings.h>

int main() {
  const auto values = tools::readings();
  pluss::tils::println("spread {}", values.max().item<double>() - values.min().item<double>());
}
