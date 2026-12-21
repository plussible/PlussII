<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d67725b415a9 -->

# `lymph::models::Model::decode`

[Back to `lymph::models::Model`](../Model.md)

`decode` turns a `Series` of integer codes back into the text they stand for, using the categories
the model fixed when it learned.

## Signature

```cpp
std::vector<std::string> lymph::models::Model::decode(
    const pluss::Series& codes,
    const std::string& column) const;
```

## What It Does

A classifier trained on a text label predicts integer codes. `decode(model.infer(frame, options),
"label")` gives the labels as text, row for row, in the order of the rows given to `infer`. It reads
the same lists as [`categories`](categories.md), so the code-to-text mapping is the one `learn` used.

## Parameters

`codes`
: A `Series` of whole numbers — typically what `infer` returned. Any shape is read flat, and any
  numeric type is accepted.

`column`
: The factorized column whose categories to use; for predictions, the label column.

## Returns

One string per element of `codes`.

## Errors

Raises `pluss::Error` when `column` was not factorized by `learn_`, or when a code is not a whole
number inside `0 … categories(column).size() - 1`.

## Practical Examples

Checklist: predictions decoded for a frame (Example 1), hand-written codes (Example 2), a code outside
the categories and a column with none — both errors (Example 3).

### Example 1

Predictions back to the original labels, row for row.

```cpp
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
```

Output

```text
row 0: dog -> dog
row 1: cat -> cat
row 2: bird -> bird
row 3: dog -> dog
row 4: cat -> cat
row 5: bird -> bird
row 6: dog -> dog
row 7: cat -> cat
row 8: bird -> bird
```

### Example 2

Codes written by hand, here in the order dog, bird, cat.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// decode on codes written by hand.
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

  const pluss::Series codes = pluss::make_series({2.0, 0.0, 1.0}, {3}, f64);
  for (const std::string& name : model.decode(codes, "kind")) {
    std::cout << name << "\n";
  }
  return 0;
}
```

Output

```text
dog
bird
cat
```

### Example 3

A code outside the categories, then a column that was never factorized.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// A code outside the categories, and a column that was not factorized: pluss::Error.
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

  try {
    (void)model.decode(pluss::make_series({7.0}, {1}, f64), "kind");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    (void)model.decode(pluss::make_series({0.0}, {1}, f64), "size");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Model::decode: code 7.000000 is not a category of column 'kind'.
Model::categories: column 'size' was not factorized by learn_().
```

## See Also

- [`categories`](categories.md) — the lists `decode` reads.
- [`infer`](infer.md) — produces the codes.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="categories.html">
    <span class="label">Previous</span>
    <span class="title">categories</span>
  </a>
  <a class="next-link" href="feature_transformer.html">
    <span class="label">Next</span>
    <span class="title">feature_transformer</span>
  </a>
</div>
<!-- apiref:nav:end -->
