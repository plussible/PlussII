<!-- pluss-hand-authored -->

# Pane::band

[Back to Pane API Reference](../../pane_api_reference)

## Signature

```cpp
template <class X, class Lower, class Upper>
Trace& Pane::band(X&& x, Lower&& lower, Upper&& upper)
```

## What It Does

Adds the area between a lower and an upper line, such as the band around a forecast or the range between a daily minimum and maximum. For each `x[i]` the band is filled from `lower[i]` up to `upper[i]`, and its edges are drawn as lines.

A band is the kind of trace that [`Pane::ribbon`](ribbon.md) makes with a second edge: a ribbon alone fills down to a constant base, and a band fills between two series. Draw the central line of a forecast with [`Pane::trend`](trend.md) after the band so that it sits on top. The band takes its colour from the palette, and [`Trace::stroke`](../trace/stroke.md) and [`Trace::label`](../trace/label.md) change its colour and its legend entry.

## Parameters

**x** (`Series`-convertible)

The positions along the horizontal axis.

**lower** (`Series`-convertible)

The lower edge for each `x`.

**upper** (`Series`-convertible)

The upper edge for each `x`.

## Returns

`Trace&`
    The new trace.

## Errors

Throws `pluss::Error` on a pane that is not flat. The message is "band requires a planar pane".

## Practical Examples

Checklist: a band behind a line, with a legend (Example 1), a band on its own with a colour (Example 2), a pane that is not flat (Example 3).

### Example 1

A forecast with its band: the line in the middle and the area between a lower and an upper line behind it.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A forecast with its band: the line in the middle and the area between a lower and an upper line behind it.
  auto fig = studio("band_forecast");
  auto& pane = fig.pane2("Forecast");
  const auto month = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6});
  const auto mid = pluss::make_series(std::vector<double>{10, 12, 13, 15, 16, 18});
  pane.band(month, pluss::make_series(std::vector<double>{9, 10.5, 11, 12, 12.5, 14}),
            pluss::make_series(std::vector<double>{11, 13.5, 15, 18, 19.5, 22}))
      .label("interval");
  pane.trend(month, mid).label("forecast");
  pane.legend(KeyPlace::NorthWest);
  fig.save_svg("band_1.svg");
}
```

![A forecast with its band: the line in the middle and the area between a lower and an upper line behind it](img/band_1.svg)

### Example 2

A band can stand alone: the range between a minimum and a maximum for each day, with a colour of its own.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A band can stand alone: the range between a minimum and a maximum for each day, with a colour of its own.
  auto fig = studio("band_range");
  auto& pane = fig.pane2("Daily range");
  const auto day = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6, 7});
  pane.band(day, pluss::make_series(std::vector<double>{14, 13, 15, 12, 11, 13, 14}),
            pluss::make_series(std::vector<double>{22, 24, 25, 21, 19, 23, 24}))
      .stroke(Rgba::from_hex("#2E7D32"));
  fig.save_svg("band_2.svg");
}
```

![A band can stand alone: the range between a minimum and a maximum for each day, with a colour of its own](img/band_2.svg)

### Example 3

A band is drawn on a flat pane; asking for one on a three-dimensional pane is refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A band is drawn on a flat pane; asking for one on a three-dimensional pane is refused.
  auto fig = studio("band_errors");
  auto& pane = fig.pane3("Space");
  try {
    pane.band(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
              pluss::make_series(std::vector<double>{2, 3}));
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
```


Output

```text
band requires a planar pane
```

## See Also

- [`Pane::ribbon`](ribbon.md): the area down to a constant base.
- [`Pane::trend`](trend.md): the line to draw over the band.
- [`Trace::stroke`](../trace/stroke.md): the colour of the band.
