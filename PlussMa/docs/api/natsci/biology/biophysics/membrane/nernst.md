# `membrane::nernst`

[Back to Membrane potentials](../membrane.md)

The voltage at which an ion is in balance across a membrane.

## Signature

```cpp
pluss::Series membrane::nernst(
    const pluss::Series& outside,
    const pluss::Series& inside,
    double valence,
    double rt_over_f);

pluss::Series membrane::nernst(
    const pluss::Series& outside,
    const pluss::Series& inside,
    const pluss::Series& valence,
    double rt_over_f);
```

## What It Does

Evaluates the Nernst voltage

```{math}
E = \frac{RT}{zF}\ln\frac{c_\text{out}}{c_\text{in}}
```

for the ion with the concentrations {math}`c_\text{out}` and {math}`c_\text{in}` and the valence {math}`z`. Give the valence as a number when every ion has the same one, and as a `Series` when each ion has its own; the two forms give the same value for the same ion. The voltage comes out in the unit of `rt_over_f`.

## Parameters

`outside`
: Concentration outside the cell, in any one unit, as a `Series` of any shape; every value must be positive.

`inside`
: Concentration inside the cell, in the same unit and broadcast against `outside`; every value must be positive.

`valence`
: The charge number of the ion. A number applies to every element. A `Series` broadcasts against the concentrations, so one value per ion on the last axis serves any number of cells on the leading axes. Negative for an anion, and never zero.

`rt_over_f`
: The thermal voltage {math}`RT/F` in the voltage unit wanted, for example 26.7 for millivolts at body temperature. Changing it scales every result.

## Returns

A `Series` with the broadcast shape of the concentrations (and of `valence` for the `Series` form), holding {math}`(RT/zF)\ln(c_\text{out}/c_\text{in})`.

## Errors

`pluss::Error` if a concentration is not positive or the valence (any element of it) is zero.

## Practical Examples

### Example 1

One valence for several concentration pairs.

<!-- example: natsci/reference/membrane/nernst_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // one valence for every ion: potassium in a cell, RT/F = 26.7 mV
  const auto outside = vec({4.0, 5.0, 10.0});
  const auto inside = vec({140.0, 140.0, 140.0});
  out.writeln("outside (mM)      ", outside);
  out.writeln("potassium (mV)    ", membrane::nernst(outside, inside, 1.0, 26.7));
}
```

Output

```text
outside (mM)      [4.00, 5.00, 10.00]
potassium (mV)    [-94.93, -88.97, -70.46]
```
<!-- /example -->

### Example 2

A valence for each ion, in one call.

<!-- example: natsci/reference/membrane/nernst_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a valence for each ion: sodium, potassium, chloride, calcium
  const auto outside = vec({145.0, 4.0, 110.0, 2.0});
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001});
  const auto valence = vec({1.0, 1.0, -1.0, 2.0});
  out.writeln("equilibrium voltages (mV) for Na, K, Cl, Ca = ", membrane::nernst(outside, inside, valence, 26.7));
}
```

Output

```text
equilibrium voltages (mV) for Na, K, Cl, Ca = [66.53, -94.93, -64.02, 132.21]
```
<!-- /example -->

### Example 3

A leading axis of cells with the valences broadcast along it.

<!-- example: natsci/reference/membrane/nernst_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // the valences broadcast against concentrations with a leading axis: three cells, four ions
  const auto outside = vec({145.0, 4.0, 110.0, 2.0}).unsqueeze(0).expand({3, 4}).contiguous();
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001}).unsqueeze(0).mul(vec({1.0, 0.8, 1.5}).unsqueeze(-1));
  const auto valence = vec({1.0, 1.0, -1.0, 2.0});
  out.writeln("shape ", membrane::nernst(outside, inside, valence, 26.7).sizes()[0], " x ", membrane::nernst(outside, inside, valence, 26.7).sizes()[1]);
  out.writeln("voltages (mV), a row per cell");
  const auto e = membrane::nernst(outside, inside, valence, 26.7);
  for (int i = 0; i < 3; ++i) out.writeln(e.select(0, i));
}
```

Output

```text
shape 3 x 4
voltages (mV), a row per cell
[66.53, -94.93, -64.02, 132.21]
[72.49, -88.97, -69.98, 135.19]
[55.71, -105.75, -53.20, 126.80]
```
<!-- /example -->

### Example 4

The checks on the valence and the concentrations.

<!-- example: natsci/reference/membrane/nernst_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a zero valence in the Series is rejected, and so is a concentration that is not positive
  try { (void)membrane::nernst(vec({145.0, 4.0}), vec({12.0, 140.0}), vec({1.0, 0.0}), 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)membrane::nernst(vec({145.0}), vec({0.0}), vec({1.0}), 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)membrane::nernst(vec({145.0}), vec({12.0}), 0.0, 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
}
```

Output

```text
natsci: nernst: valence must be non-zero
natsci: nernst: inside must be strictly positive
natsci: nernst: valence must be non-zero
```
<!-- /example -->

## See Also

- [Membrane potentials](../membrane.md)
