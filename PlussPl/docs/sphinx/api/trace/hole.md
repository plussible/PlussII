<!-- pluss-hand-authored -->

# Trace::hole

[Back to Trace API Reference](../../trace_api_reference)

## Signature

```cpp
double Trace::hole() const noexcept

Trace& Trace::hole(double share)
```

## What It Does

Leaves the centre of a pie empty, so that its slices form a ring. `share` is the part of the radius that stays empty: 0 is a whole pie, 0.5 leaves the middle half of the radius empty, and the share must stay below 1. The slices keep their angles; only their inner edge moves out. Each slice is drawn as a closed band between the inner and the outer arc.

The setting affects pie traces, the ones [`Pane::wedge`](../pane/wedge.md) and [`flash::pieplot`](../flash/pieplot.md) add. On any other kind of trace it is stored and read back, and changes nothing. [`flash::donutplot`](../flash/donutplot.md) is a pie with the hole already set. `hole()` reads the share back; a new trace has none, so it reads 0.

## Parameters

**share** (`double`, setter only)

The part of the radius left empty, from 0 up to but not including 1. A larger share makes a thinner ring; 0 draws a whole pie.

## Returns

`double` (getter)
    The share left empty, 0 for a trace that has none set.

`Trace&` (setter)
    The same trace, for chaining.

## Errors

The setter throws `pluss::Error` when `share` is below 0, is 1 or more, or is not a number. The message is "hole: the share of the radius left empty must be at least 0 and below 1".

## Practical Examples

Checklist: a pie and a ring side by side (Example 1), a thin and a thick ring (Example 2), reading the share and switching it off (Example 3), the two kinds of share that are refused (Example 4).

### Example 1

The same three slices twice: a whole pie, then a ring with the middle half empty.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The same three slices twice: a whole pie, then a ring with the middle half empty.
  auto fig = studio("hole_pie_and_ring");
  auto& whole = fig.pane2("Whole pie");
  whole.wedge(pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"});
  auto& ring = fig.pane2("Ring");
  ring.wedge(pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"}).hole(0.5);
  fig.save_svg("hole_1.svg");
}
```

![The same three slices twice: a whole pie, then a ring with the middle half empty](img/hole_1.svg)

### Example 2

A thin ring and a thick one: the share is the part of the radius that stays empty.

```cpp
#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A thin ring and a thick one: the share is the part of the radius that stays empty.
  auto fig = studio("hole_widths");
  auto& thin = fig.pane2("hole(0.8)");
  thin.wedge(pluss::make_series(std::vector<double>{4, 3, 2, 1}), {"a", "b", "c", "d"}).hole(0.8);
  auto& thick = fig.pane2("hole(0.2)");
  thick.wedge(pluss::make_series(std::vector<double>{4, 3, 2, 1}), {"a", "b", "c", "d"}).hole(0.2);
  fig.save_svg("hole_2.svg");
}
```

![A thin ring and a thick one: the share is the part of the radius that stays empty](img/hole_2.svg)

### Example 3

The getter reads the share back; a pie starts with no hole, and 0 puts it back.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter reads the share back; a pie starts with no hole, and 0 puts it back.
  auto fig = studio("hole_readback");
  auto& pane = fig.pane2("Readback");
  Trace& pie = pane.wedge(pluss::make_series(std::vector<double>{1, 2, 3}));
  std::cout << "default: " << pie.hole() << "\n";
  pie.hole(0.6);
  std::cout << "after hole(0.6): " << pie.hole() << "\n";
  pie.hole(0.0);
  std::cout << "after hole(0): " << pie.hole() << "\n";
}
```


Output

```text
default: 0
after hole(0.6): 0.6
after hole(0): 0
```

### Example 4

A share of 1 would leave nothing to draw and a negative share has no meaning; both are refused.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A share of 1 would leave nothing to draw, and a negative share has no meaning; both are refused.
  auto fig = studio("hole_errors");
  auto& pane = fig.pane2("Errors");
  Trace& pie = pane.wedge(pluss::make_series(std::vector<double>{1, 2, 3}));
  for (const double share : {1.0, -0.1}) {
    try {
      pie.hole(share);
    } catch (const pluss::Error& e) { std::cout << "hole(" << share << "): " << e.message() << "\n"; }
  }
}
```


Output

```text
hole(1): hole: the share of the radius left empty must be at least 0 and below 1
hole(-0.1): hole: the share of the radius left empty must be at least 0 and below 1
```

## See Also

- [`Pane::wedge`](../pane/wedge.md): adds the pie this setting applies to.
- [`flash::pieplot`](../flash/pieplot.md): a pie with labels in one call.
- [`flash::donutplot`](../flash/donutplot.md): a pie with its hole already set.
