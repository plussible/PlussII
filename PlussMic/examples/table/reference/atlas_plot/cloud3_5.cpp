#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().cloud3("a", "b", "c").save_svg("cloud.svg");
    std::cout << "saved cloud.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "cloud: " << e.message() << "\n";
  }
  return 0;
}
