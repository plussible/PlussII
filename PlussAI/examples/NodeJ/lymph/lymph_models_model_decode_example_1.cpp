#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// decode(infer(...), label): predicted codes back to the original text labels.
int main() {
  namespace lymph = pluss::ai::lymph;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // A text label ("kind") and a text feature ("colour") next to a number.
  const std::vector<std::string> kind = {"dog", "cat", "bird", "dog", "cat", "bird", "dog", "cat", "bird"};
  const std::vector<std::string> colour = {"red", "blue", "red", "blue", "red", "blue", "red", "blue", "red"};
  const std::vector<double> size = {9.0, 4.0, 1.0, 9.1, 4.1, 1.1, 9.2, 4.2, 1.2};
  const DataFrame frame({
      {"size", Shelf(pluss::make_series(size, {9}, f64))},
      {"colour", Shelf(pluss::make_note(colour))},
      {"kind", Shelf(pluss::make_note(kind))},
  });
  const lymph::DataFrameBatchOptions options{
      .label_feature = "kind", .note_policy = lymph::DataNotePolicy::Factorize};
  auto model = lymph::models::decision_tree_classifier();
  model.learn_(frame, options);

  const std::vector<std::string> predicted = model.decode(model.infer(frame, options), "kind");
  for (std::size_t row = 0; row < predicted.size(); ++row) {
    std::cout << "row " << row << ": " << kind[row] << " -> " << predicted[row] << "\n";
  }
  return 0;
}
