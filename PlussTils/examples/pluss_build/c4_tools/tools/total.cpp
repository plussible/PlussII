#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <tools/readings.h>

int main() { pluss::tils::println("total {}", tools::readings().sum().item<double>()); }
