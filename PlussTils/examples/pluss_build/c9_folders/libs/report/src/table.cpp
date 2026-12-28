#include <report/table.h>
#include <shapes/area.h>

std::string describe(double side) {
  return "side " + std::to_string(static_cast<int>(side)) + ": square " + std::to_string(static_cast<int>(square_area(side))) + ", circle " +
         std::to_string(static_cast<int>(circle_area(side)));
}
