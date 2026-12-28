// A test that is known to fail until the data is corrected.
#include <tools/readings.h>

int main() { return tools::readings().numel() == 7 ? 0 : 1; }
