#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exam_rows = DataFrame({
      {"campus", Shelf(pluss::make_note({"North", "North", "West", "West"}))},
      {"exam",   Shelf(pluss::make_note({"Midterm", "Final", "Midterm", "Final"}))},
      {"score",  Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0}))},
  });
  HeatmapPlotOptions annotate_options;
  annotate_options.annotate_levels = true;

  auto chart = exam_rows.plot().heatmap(
      "campus", "exam", "score", DataFrame::GroupOp::Count, annotate_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
