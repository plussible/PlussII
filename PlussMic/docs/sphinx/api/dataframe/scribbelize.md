<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5203fc4867d6 -->

# DataFrame::scribbelize

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
pluss::scribble::Registry DataFrame::scribbelize()

pluss::scribble::Registry DataFrame::scribbelize(const pluss::kindle::KindelizePolicy& policy)
```

## What It Does

This is an explicit bridge between PlussMic models so you can switch to the representation that fits the next task.

## Parameters

**policy**

Policy object that changes the structural behavior of this overload.

## Returns

`pluss::scribble::Registry`
    Value produced by this call.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Call the simplest overload.

<!-- example: table/reference/dataframe/scribbelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"id", pluss::table::Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto out = df.scribbelize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [1, 2, 3]
sales | Series | 3      | [100, 120, 90]
city  | Note   | 3      | [Accra, Tema, Kumasi]
========================================================================================================================
```
<!-- /example -->

### Example 2

Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

<!-- example: table/reference/dataframe/scribbelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"id", pluss::table::Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto out = df.scribbelize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 3      | [1, 2, 3]
sales | Series | 3      | [100, 120, 90]
city  | Note   | 3      | [Accra, Tema, Kumasi]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/scribbelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"id", pluss::table::Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.scribbelize();
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: DataFrame::scribbelize requires a defined DataFrame
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scan.html">
    <span class="label">Previous</span>
    <span class="title">scan</span>
  </a>
  <a class="next-link" href="se.html">
    <span class="label">Next</span>
    <span class="title">se</span>
  </a>
</div>

