#include <tools/readings.h>

int main() { return tools::readings().sum().item<double>() == 108.0 ? 0 : 1; }
