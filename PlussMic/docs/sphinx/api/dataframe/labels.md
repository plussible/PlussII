<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3bdcc612e1e3 -->

# DataFrame::labels

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameLabelAccessor DataFrame::labels() const
```

## What It Does

Enters a dedicated accessor for everything to do with the **case-label axis** — the
per-row index every frame carries alongside its features. `labels()` itself does
nothing but bind the accessor to the current frame; the accessor exposes around
thirty methods covering inspection (`.values()`, `.names()`, `.part()`), promoting a
feature into the label axis and back (`.set()`, `.reset()`), reordering
(`.sort()`, `.align()`), set-style operations between two label shelves (`.unite()`,
`.intersect()`, `.diff()`, `.symdiff()`), positional lookup (`.find()`, `.pos()`), and
distinct/duplicate inspection (`.distinct()`, `.duplicated()`, `.repeated()`,
`.freq()`) — the label-axis counterparts of the same-named `DataFrame` methods, but
operating on row labels instead of feature values.

This page previews the accessor's most common entry points. Every one of its methods
has its own dedicated, example-rich reference page — start at the
[DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)
and use its left sidebar to jump straight to any method (`values`, `set`, `reset`,
`sort`, `unite`, `distinct`, and more).

- `labels()` is the dedicated surface for row-label operations, kept separate from
  `features()` and the feature-axis surface (`feataxis()`), which operate on column
  names instead.
- `.set(feature, true)` promotes a feature into the label axis and drops it from the
  columns; `.set(feature, false)` (the default) keeps the source feature as an
  ordinary column alongside the new label axis.
- `.reset(name)` is the inverse of `.set()`: it materializes the current label axis
  back into an ordinary feature under the given name.

## Parameters

`labels()` itself takes no parameters. See each accessor method's own signature for
what it accepts.

## Returns

`DataFrameLabelAccessor`
    A lightweight accessor bound to the current frame. Methods that inspect labels
    return a `Shelf`, `bool`, or `std::vector<std::string>`; methods that transform
    the label axis or the frame return a new `DataFrame`. The source frame is never
    mutated.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the current case-label axis as a plain `Shelf`.

<!-- example: table/reference/dataframe/labels_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  std::cout << sales; std::cout << "\n";
  auto labels = sales.labels().values();
  std::cout << labels; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | id    units
------------------
c1   | 1     10   
c2   | 2     7    
c3   | 3     12   
------------------
[3 cs x 2 feat]
0  c1
1  c2
2  c3
ptype: Note
```
<!-- /example -->

### Example 2

Promote a feature into the case-label axis, dropping it from the columns.

<!-- example: table/reference/dataframe/labels_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto labels = sales.labels().values();
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Kumasi"}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));

  auto by_city = customers.labels().set("city", /*drop_feature=*/true);
  std::cout << by_city; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
       | id  
-------------
Tema   | 1   
Accra  | 2   
Kumasi | 3   
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Sort the frame by its case labels.

<!-- example: table/reference/dataframe/labels_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto labels = sales.labels().values();
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Kumasi"}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto by_city = customers.labels().set("city", /*drop_feature=*/true);
  auto sorted_by_city = by_city.labels().sort();
  std::cout << sorted_by_city; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
       | id  
-------------
Accra  | 2   
Kumasi | 3   
Tema   | 1   
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/labels_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"units", Shelf(pluss::make_series({10.0, 7.0, 12.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  DataFrame bad;
  try {
    auto labels = bad.labels().values();
  } catch (const pluss::Error& e) {
    std::cout << "labels: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
labels: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::feataxis`](feataxis.md): the equivalent dedicated accessor for feature
  *names*, rather than case labels.
- [`DataFrame::case_study`](case_study.md): select rows by label or position, once you
  know what the label axis looks like.
- [`DataFrame::sort`](sort.md): the value-order planning surface, separate from
  `labels().sort()` which owns case-axis ordering.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kurtosis.html">
    <span class="label">Previous</span>
    <span class="title">kurtosis</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>

