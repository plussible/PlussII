<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e485d1021828 -->

# Shelf::framerize

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
DataFrame Shelf::framerize(std::string_view name = {})
```

Reshape this Shelf into a one-column `DataFrame` -- the 1-D to 2-D step: it widens one column into a frame.

Reach for it at the end of a reducing chain that lands on a Shelf you actually want to present or carry as a frame: `df.ndistinct(false).arrange(false)` gives you a Shelf, and `.framerize("unique_values")` turns it into a labelled one-column frame that renders with `DataFrame`'s aligned table layout instead of the terser Shelf view.

The single output column takes `name`. This Shelf's display labels -- its index -- become the frame's cases, so a sorted cardinality Shelf produces a frame whose row index is the feature names in sorted order.

## What It Does



Column-name resolution: an explicit non-empty `name` wins; otherwise the Shelf's own name is used; otherwise the column is labelled `x`.

The Shelf's own name is not copied onto the column -- only the resolved column name applies. The index, if present, is moved to the frame's cases rather than duplicated on the column.

`DataFrame::to_frame(...)` is a different operation (contingency / wide reshape of an existing frame). Use `framerize` for the Shelf to one-column-frame direction.

## Parameters

**name**

The name of the single output column.

- pass a name for a self-describing column (`"unique_values"`, `"count"`, ...)
- leave it empty to fall back to this Shelf's own name, or to `x` if the Shelf is unnamed

## Returns

`DataFrame`
    A frame with exactly one feature. Its cases are this Shelf's display labels when it has them, otherwise the default `0..n-1` positions. Values and missing-ness are carried across unchanged.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Cardinality report: a reduced Shelf becomes a labelled one-column frame.

<!-- example: table/reference/shelf/framerize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = Shelf(pluss::make_series({5.0, 3.0, 3.0, 2.0}))
                    .label().set(Shelf(pluss::make_note({"minutes", "branch", "runner", "status"})))
                    .name("ndistinct");

  auto out = counts.framerize("unique_values");
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=======================
        | unique_values
-----------------------
minutes | 5            
branch  | 3            
runner  | 3            
status  | 2            
-----------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

No argument: the column takes the Shelf's own name.

<!-- example: table/reference/shelf/framerize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = Shelf(pluss::make_series({5.0, 3.0, 3.0, 2.0}))
                    .label().set(Shelf(pluss::make_note({"minutes", "branch", "runner", "status"})))
                    .name("ndistinct");

  auto out = counts.framerize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
===================
        | ndistinct
-------------------
minutes | 5        
branch  | 3        
runner  | 3        
status  | 2        
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A bare Shelf with no name and no index frames to column `x` over default cases.

<!-- example: table/reference/shelf/framerize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto out = Shelf(pluss::make_series({7.0, 8.0})).framerize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
0    | 7   
1    | 8   
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/framerize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = Shelf(pluss::make_series({5.0, 3.0, 3.0, 2.0}))
                    .label().set(Shelf(pluss::make_note({"minutes", "branch", "runner", "status"})))
                    .name("ndistinct");
  Shelf bad;
  try {
    auto out = bad.framerize();
  } catch (const pluss::Error& e) {
    std::cout << "framerize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
framerize: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- <a href="name.html"><code>Shelf::name</code></a>: set the Shelf's own name, which <code>framerize()</code> uses as the column name when no argument is given.
- <a href="label.html"><code>Shelf::label</code></a>: attach the display labels that become the frame's row index.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fold.html">
    <span class="label">Previous</span>
    <span class="title">fold</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>

