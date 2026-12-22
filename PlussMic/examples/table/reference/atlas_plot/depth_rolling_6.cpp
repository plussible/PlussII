#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    data.plot().depth_rolling("a").save_svg("rolling.svg");
    std::cout << "saved rolling.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
