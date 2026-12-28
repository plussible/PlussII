#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <convert/temperature.h>

int main() {
  const bool freezing = weather::fahrenheit(0.0) == 32.0;
  const bool boiling = weather::fahrenheit(100.0) == 212.0;
  return freezing && boiling ? 0 : 1;
}
