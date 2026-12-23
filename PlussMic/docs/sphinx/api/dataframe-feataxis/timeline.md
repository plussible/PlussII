<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0983f4ad2dab -->

# DataFrameFeatureAxisAccessor::timeline

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::timeline() const
```

## What It Does

Selects every feature whose `Shelf` kind is `Timeline` **or** `TimeIndex` —
dropping numeric (`Series`) and text (`Note`) features. Case labels and row
order are preserved unchanged.

- Includes both `Timeline` and `TimeIndex` kinds — it does not distinguish
  between them.
- If no feature is temporal, the result has zero features but the same case
  labels and row count.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with only the `Timeline`/`TimeIndex`-kind features; same case
    labels and rows as the source.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep only the temporal feature out of a mixed frame.

<!-- example: table/reference/dataframe_feataxis/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
       {"visit_date",  Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().timeline();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
======================================
     | sales_units  city    visit_date
--------------------------------------
0    | 100          Accra   2024-01-01
1    | 120          Tema    2024-01-02
2    | 90           Kumasi  2024-01-03
--------------------------------------
[3 cs x 3 feat]
=================
     | visit_date
-----------------
0    | 2024-01-01
1    | 2024-01-02
2    | 2024-01-03
-----------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
       {"visit_date",  Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}))}});
  DataFrame bad;
  try {
    auto out = bad.feataxis().timeline();
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_feataxis/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({90.0, 120.0, 100.0}))},
       {"city",        Shelf(pluss::make_note({"Kumasi", "Tema", "Accra"}))},
       {"visit_date",  Shelf(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-01T00:00:00Z"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().timeline();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
======================================
     | sales_units  city    visit_date
--------------------------------------
0    | 90           Kumasi  2024-01-03
1    | 120          Tema    2024-01-02
2    | 100          Accra   2024-01-01
--------------------------------------
[3 cs x 3 feat]
=================
     | visit_date
-----------------
0    | 2024-01-03
1    | 2024-01-02
2    | 2024-01-01
-----------------
[3 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::series`](series.md),
  [`DataFrameFeatureAxisAccessor::note`](note.md): the analogous filters for
  the other two payload kinds.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="suffix.html">
    <span class="label">Previous</span>
    <span class="title">suffix</span>
  </a>
</div>

