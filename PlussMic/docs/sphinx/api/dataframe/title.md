<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3a54210e172e -->

# DataFrame::title

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::string DataFrame::title() const
DataFrame DataFrame::title(std::string title) const
```

## What It Does

Reads or attaches a human-readable title string to the frame. The no-argument
overload reads the current title (an empty string if none was ever set); the
one-argument overload returns a **new** frame carrying `title` — the source frame is
never mutated. [`title_(title)`](title_.md) is the in-place counterpart, for setting
the title without producing a new frame.

A frame's title has no effect on its plain-text box-table rendering
(`operator<<`/[`to_string()`](to_string.md)) at all — it only surfaces as a window
title in [`show()`](show.md)'s GUI/HTML viewer backend, and is carried along
unchanged by most reshaping and selection operations elsewhere in this reference.

- Setting a title never changes any value, dtype, feature order, or case label —
  it is pure metadata.
- The one-argument overload is non-mutating, like nearly every other method in this
  reference; use [`title_()`](title_.md) for the in-place equivalent.
- Most reshaping and selection methods elsewhere in this reference carry the
  source frame's title forward onto their result unchanged.

## Parameters

**title** (`std::string`, one-argument overload only)

The title text to attach to the returned frame.

## Returns

`std::string`
    (No-argument overload) The frame's current title, or an empty string if none has
    been set.

`DataFrame`
    (One-argument overload) A new frame, identical to the source in every other
    respect, carrying `title` as its title.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Attach a title to a frame, then read it back.

<!-- example: table/reference/dataframe/title_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });

  auto titled = orders.title("sales_report");
  std::cout << titled.title() << "\n";
  return 0;
}
```

Output

```text
sales_report
```
<!-- /example -->

### Example 2

The title has no effect on the frame's own printed box table.

<!-- example: table/reference/dataframe/title_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  auto titled = orders.title("sales_report");
  std::cout << titled; std::cout << "\n";
  std::cout << orders.title() << "\n";
  return 0;
}
```

Output

```text
==================
     | id    sales
------------------
0    | 1     100  
1    | 2     120  
2    | 3     90   
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/title_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  DataFrame bad;
  try {
    auto titled = bad.title("sales_report");
  } catch (const pluss::Error& e) {
    std::cout << "title: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
title: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::title_`](title_.md): the in-place counterpart, mutating the current
  frame's title directly.
- [`DataFrame::show`](show.md): where a frame's title actually becomes visible, as a
  GUI/HTML viewer window title.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tally.html">
    <span class="label">Previous</span>
    <span class="title">tally</span>
  </a>
  <a class="next-link" href="title_.html">
    <span class="label">Next</span>
    <span class="title">title_</span>
  </a>
</div>

