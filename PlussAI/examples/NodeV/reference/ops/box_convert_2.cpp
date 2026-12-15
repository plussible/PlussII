#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

int main() {
  // Every pair of formats, converting the same box and back: nothing is lost.
  using insight::ops::BoxFormat;
  const auto box = pluss::make_series({10.0f, 20.0f, 40.0f, 60.0f}).reshape({1, 4});
  for (const auto from : {BoxFormat::Xyxy, BoxFormat::Xywh, BoxFormat::Cxcywh}) {
    for (const auto to : {BoxFormat::Xyxy, BoxFormat::Xywh, BoxFormat::Cxcywh}) {
      const auto there = insight::ops::box_convert(box, BoxFormat::Xyxy, from);
      const auto back = insight::ops::box_convert(insight::ops::box_convert(there, from, to), to, BoxFormat::Xyxy);
      std::cout << back.equal(box) << " ";
    }
  }
  std::cout << "\n";
}
