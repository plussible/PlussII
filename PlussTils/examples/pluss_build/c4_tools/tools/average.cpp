#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <tools/readings.h>

int main() { pluss::tils::println("average {}", tools::readings().mean().item<double>()); }
