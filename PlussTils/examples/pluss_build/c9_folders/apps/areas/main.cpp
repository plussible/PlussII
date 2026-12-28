#include <report/table.h>

#include <iostream>

int main() {
  for (double side : {1.0, 2.0, 3.0}) std::cout << describe(side) << "\n";
}
