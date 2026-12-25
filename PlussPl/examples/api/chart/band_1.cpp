#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A forecast with its band: the line in the middle and the area between a lower and an upper line behind it.
  auto fig = studio("band_forecast");
  auto& pane = fig.pane2("Forecast");
  const auto month = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6});
  const auto mid = pluss::make_series(std::vector<double>{10, 12, 13, 15, 16, 18});
  pane.band(month, pluss::make_series(std::vector<double>{9, 10.5, 11, 12, 12.5, 14}),
            pluss::make_series(std::vector<double>{11, 13.5, 15, 18, 19.5, 22}))
      .label("interval");
  pane.trend(month, mid).label("forecast");
  pane.legend(KeyPlace::NorthWest);
  fig.save_svg("band_1.svg");
}
