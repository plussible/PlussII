#include "09_notebook_stress/geometry/shapes.h"

namespace stress {

std::vector<std::unique_ptr<Shape>> make_shapes(int n) {
  std::vector<std::unique_ptr<Shape>> shapes;
  for (int i = 0; i < n; ++i) {
    if (i % 2 == 0) shapes.push_back(std::make_unique<Circle>(1.0 + i));
    else shapes.push_back(std::make_unique<Rect>(1.0 + i, 2.0));
  }
  return shapes;
}

double total_area(const std::vector<std::unique_ptr<Shape>>& shapes) {
  double sum = 0.0;
  for (const auto& s : shapes) sum += s->area();
  return sum;
}

}  // namespace stress
