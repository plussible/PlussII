<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b82e860236f1 -->

# DataFrameFeatureAxisAccessor::duration

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::duration()
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

`None`

## Returns

`DataFrame`
    Value produced by this call.

## Practical Examples

### Example 1

Call the simplest overload.

<!-- example: table/reference/dataframe_feataxis/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"sales_units", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"sales_price", pluss::table::Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto feataxis = df.feataxis();

  auto out = feataxis.duration();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====
    
----
0   
1   
2   
----
[3 cs x 0 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_feataxis/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"sales_units", pluss::table::Shelf(pluss::make_series({90.0, 120.0, 100.0}))},
      {"sales_price", pluss::table::Shelf(pluss::make_series({1.8, 2.0, 1.5}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Kumasi", "Tema", "Accra"}))},
  });
  auto feataxis = df.feataxis();

  auto out = feataxis.duration();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====
    
----
0   
1   
2   
----
[3 cs x 0 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_feataxis/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"sales_units", pluss::table::Shelf(pluss::make_series({120.0, 90.0, 100.0}))},
      {"sales_price", pluss::table::Shelf(pluss::make_series({2.0, 1.8, 1.5}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Tema", "Kumasi", "Accra"}))},
  });
  auto feataxis = df.feataxis();

  auto out = feataxis.duration();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====
    
----
0   
1   
2   
----
[3 cs x 0 feat]
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="next-link" href="like.html">
    <span class="label">Next</span>
    <span class="title">like</span>
  </a>
</div>

