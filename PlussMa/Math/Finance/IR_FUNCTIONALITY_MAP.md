# Interest-Rate Functionality Map

## Interest-rate usage buckets
Our work was inspired by established financial-instrument toolkits, which were also used as benchmarks for correctness.
- Tree/model construction: Hull-White, CIR, HJM, Black-Derman-Toy, Black-Karasinski
- Core fixed-income pricing on trees: bonds, fixed legs, floating legs, swaps
- IR derivatives: caps, floors, swaptions, bond options, floating-rate options
- Calibration/fit helpers: calibration to caps, floors, and cap/floor sets
- Curve/spread/risk utilities: option-adjusted spread, sensitivities, effective rates

## Current Pluss coverage
- Path simulation:
  - `rates::vasicek_paths`, `rates::cir_paths`, `rates::hull_white_paths`, `rates::hjm_paths`
- Bond discounting:
  - `rates::vasicek_zcb`, `rates::cir_zcb`, `rates::hull_white_zcb`, `rates::hjm_zcb_mc`
- Object APIs:
  - `models::VasicekRate`, `models::CirRate`, `models::HullWhiteRate`, `models::HjmRate`
- Calibration:
  - rate calibration routes in `calibration::` and object `calibrate()/calibrate_inplace()`

## Additions planned for broader IR coverage
- Fixed-income pricers on top of rate models:
  - coupon bond PV, fixed leg PV, floating leg PV, vanilla IRS PV
- IR option layer:
  - bond options, cap/floor (caplet/floorlet strip), swaptions
- Sensitivity and spread layer:
  - DV01/PV01, model greeks, OAS-style spread solve
- Calibration utilities:
  - direct cap/floor/swaption objective builders (tooling only, optimizer user-driven)

## Implementation direction
- Reuse existing `rates` simulators and ZCB kernels as the common engine.
- Keep pricing APIs Series-first and vectorized.
- Expose both functional and object facades, matching the current finance design.
