<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c9645f82e19 -->

# `lymph::models::Model::categories`

[Back to `lymph::models::Model`](../Model.md)

`categories` lists the text that each integer code of a factorized column stands for. A model that
learned from a frame with `DataNotePolicy::Factorize` holds one list per text column and one for a
text label; `categories` hands the list back.

## Signature

```cpp
std::vector<std::string> lymph::models::Model::categories(const std::string& column) const;
```

## What It Does

Factorizing replaces each distinct text of a column by an integer code, assigned in sorted text
order, so `"bird"`, `"cat"`, `"dog"` become `0`, `1`, `2`. A classifier trained on a text label
predicts those codes. `categories(column)[code]` is the text behind a code. Use it to read a code
you meet in a prediction, a score matrix column or a fitted parameter; [`decode`](decode.md) does the
lookup for a whole `Series` of predictions at once.

The lists are fixed when [`learn`](learn.md) runs and travel with a clone, a saved bundle and a
loaded model.

## Parameters

`column`
: The name of a column of the frame given to `learn` — the label column or a text feature. A column
  that was numeric, or was not part of the model's data, has no categories.

## Returns

The categories in code order: element `i` is the text of code `i`.

## Errors

Raises `pluss::Error` when `column` was not factorized by `learn_` (a numeric column, an unknown name,
or a model that has not learned yet).

## Practical Examples

Checklist: the label column (Example 1), a text feature (Example 2), a column with no categories — an
error (Example 3).

### Example 1

The label column: the codes a classifier predicts, in order.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// categories(label): the text each class code stands for, in code order.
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

  const std::vector<std::string> names = model.categories("kind");
  for (std::size_t code = 0; code < names.size(); ++code) {
    std::cout << "code " << code << " = " << names[code] << "\n";
  }
  return 0;
}
```

Output

```text
code 0 = bird
code 1 = cat
code 2 = dog
```

### Example 2

A text feature is coded the same way.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// categories(feature): a text feature is coded the same way, by sorted text.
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

  const std::vector<std::string> names = model.categories("colour");
  for (std::size_t code = 0; code < names.size(); ++code) {
    std::cout << "colour code " << code << " = " << names[code] << "\n";
  }
  return 0;
}
```

Output

```text
colour code 0 = blue
colour code 1 = red
```

### Example 3

A numeric column has no categories.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/lymph.h>

#include <iostream>
#include <string>
#include <vector>

// A column that was not factorized has no categories: pluss::Error.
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
    (void)model.categories("size");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Model::categories: column 'size' was not factorized by learn_().
```

## See Also

- [`decode`](decode.md) — turn a `Series` of codes into text.
- [`learn`](learn.md) — fixes the categories.
- [`infer`](infer.md) — returns the codes.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="assess.html">
    <span class="label">Previous</span>
    <span class="title">assess</span>
  </a>
  <a class="next-link" href="decode.html">
    <span class="label">Next</span>
    <span class="title">decode</span>
  </a>
</div>
<!-- apiref:nav:end -->
