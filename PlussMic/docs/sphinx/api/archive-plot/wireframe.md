<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 88cf6bfd5895 -->

# ArchivePlotAccessor::wireframe

[Back to ArchivePlotAccessor API Reference](../../archive_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::wireframe(std::string_view key) const
pluss::pl::Studio pluss::kindle::ArchivePlotAccessor::wireframe(std::string_view key, const pluss::table::Wireframe3DPlotOptions& options) const
```

## What It Does

Draws one key as a 3D open mesh: the same grid as [`surface`](surface.md), drawn as lines you can see through.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to draw. |
| `options` | A `Wireframe3DPlotOptions` with `scene` and `trace` settings. |

## Returns

A `pluss::pl::Studio`: call `save_pdf`, `save_svg` or `show` on it; it cannot be printed with `<<`.

## Errors

Raises `pluss::Error` when a key named is not in the archive (the message names the closest key and lists the keys there are), when the archive has no catalogs, and when the archive was declared without a value.

## Practical Examples

### Example 1

A key as a wireframe.

<!-- example: kindle/reference/archive_plot/wireframe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  data.plot().wireframe("a").save_svg("wire.svg");
  std::cout << "saved wire.svg\n";
  return 0;
}
```

Output

```text
saved wire.svg
```
<!-- /example -->

![Output of Example 1](img/wireframe-1.svg)

### Example 2

The depth labels, when set, name the depth axis.

<!-- example: kindle/reference/archive_plot/wireframe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  data.plot().wireframe("b").save_svg("labelled.svg");
  std::cout << "saved labelled.svg\n";
  return 0;
}
```

Output

```text
saved labelled.svg
```
<!-- /example -->

![Output of Example 2](img/wireframe-2.svg)

### Example 3

With options: a thicker line.

<!-- example: kindle/reference/archive_plot/wireframe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::Wireframe3DPlotOptions options;
  options.trace.line_width = 2.0F;
  data.plot().wireframe("a", options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
```

Output

```text
saved styled.svg
```
<!-- /example -->

![Output of Example 3](img/wireframe-3.svg)

### Example 4

An error: a key that is not there.

<!-- example: kindle/reference/archive_plot/wireframe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  try {
    data.plot().wireframe("price").save_svg("missing.svg");
    std::cout << "saved missing.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "wireframe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
wireframe: Archive::plot().wireframe: unknown key 'price'. Available keys = [a, b, c]. Fix the spelling or remove 'price'.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be drawn.

<!-- example: kindle/reference/archive_plot/wireframe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.plot().wireframe("a").save_svg("wire.svg");
    std::cout << "saved wire.svg\n";
  } catch (const pluss::Error& e) {
    std::cout << "wire: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
wire: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`frames`](frames.md): another plot
- [`depth`](depth.md): another plot
- [`depth_compare`](depth_compare.md): another plot
- [`depth_facet`](depth_facet.md): another plot
- [`depth_rolling`](depth_rolling.md): another plot
- [`surface`](surface.md): another plot
- [`cloud3`](cloud3.md): another plot
- [`triplot`](triplot.md): another plot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="triplot.html">
    <span class="label">Previous</span>
    <span class="title">triplot</span>
  </a>
</div>
