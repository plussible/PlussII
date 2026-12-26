#ifndef NB_STRESS_SHAPES_H
#define NB_STRESS_SHAPES_H

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace stress {

class Shape {
 public:
  virtual ~Shape() = default;
  virtual double area() const = 0;
  virtual std::string name() const = 0;
};

class Circle final : public Shape {
 public:
  explicit Circle(double r = 1.0) : r_(r) {}
  double area() const override { return 3.14159265358979323846 * r_ * r_; }
  std::string name() const override { return "circle"; }
 private:
  double r_;
};

class Rect final : public Shape {
 public:
  Rect(double w = 1.0, double h = 1.0) : w_(w), h_(h) {}
  double area() const override { return w_ * h_; }
  std::string name() const override { return "rect"; }
 private:
  double w_, h_;
};

std::vector<std::unique_ptr<Shape>> make_shapes(int n);
double total_area(const std::vector<std::unique_ptr<Shape>>& shapes);

template <typename T>
T clamp_to(T value, T low, T high) { return value < low ? low : (value > high ? high : value); }

}  // namespace stress

#endif
