#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A band can stand alone: the range between a minimum and a maximum for each day, with a colour of its own.
  auto fig = studio("band_range");
  auto& pane = fig.pane2("Daily range");
  const auto day = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6, 7});
  pane.band(day, pluss::make_series(std::vector<double>{14, 13, 15, 12, 11, 13, 14}),
            pluss::make_series(std::vector<double>{22, 24, 25, 21, 19, 23, 24}))
      .stroke(Rgba::from_hex("#2E7D32"));
  fig.save_svg("band_2.svg");
}
