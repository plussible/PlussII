<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 70eff7ab2f20 -->

# Atlas::label

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::AtlasLabelAccessor pluss::table::Atlas::label() const
```

## What It Does

Returns the accessor for the depth labels: the names, dates or numbers that say which frame is which. Its methods read, set, sort, align and compare the labels; see [`AtlasLabelAccessor`](../../atlas_label_accessor_api_reference).

## Parameters

None.

## Returns

An `AtlasLabelAccessor`.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Without labels the accessor says so.

<!-- example: table/reference/atlas/label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << std::boolalpha << (data.label().has()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

Set labels and read them.

<!-- example: table/reference/atlas/label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto labelled = data.label().set(Shelf(pluss::make_note({"mon", "tue"})));
  std::cout << labelled.label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
ptype: Note
```
<!-- /example -->

### Example 3

Look a frame up by its label afterwards.

<!-- example: table/reference/atlas/label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.loc("wed") << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 5      70    
1    | 5      80    
2    | 9      90    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().has() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
label: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`loc`](loc.md): read a frame by label

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="loc.html">
    <span class="label">Next</span>
    <span class="title">loc</span>
  </a>
</div>
