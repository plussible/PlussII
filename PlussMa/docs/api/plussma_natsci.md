# Natural Sciences API Reference

The natural sciences framework is available beneath `pluss::subsp::natsci`, in three branches: `biology`, `chemistry` and `physics`. Every model takes and returns `Series`, so batches of states and parameter sets run together and keep their dtype and platform.

```cpp
#include <pluss/ma.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
```

## Families

| Family | Concern |
|---|---|
| [Delay models](natsci/biology/population/delay.md) | Delayed logistic and blowfly growth, exact stability of linear delay equations, and a delay-equation integrator |
| [Haemodynamics](natsci/biology/biomechanics/hemodynamics.md) | Arterial haemodynamics: lumped Windkessel loads, steady and pulsatile flow in a tube, Bessel functions of complex argument and pulse-wave speed |
| [Growth laws](natsci/biology/population/growth.md) | Single-species growth laws: unlimited exponential growth, logistic and Gompertz growth to a carrying capacity, and the theta-logistic rate |
| [Population maps](natsci/biology/population/maps.md) | Discrete-time population maps `x_{t+1} = f(x_t)` and their dynamics: iteration, attractor samples for bifurcation diagrams, Lyapunov exponents, cycle detection, periodic points with their multipliers, and superstable parameters of the period-doubling cascade |
| [Structured populations](natsci/biology/population/structured.md) | Stage- and age-structured populations as matrices: building a Leslie matrix from vital rates, projecting a population forward, and reading the long-run growth rate, stable stage distribution, reproductive values, sensitivities and elasticities from the dominant eigenpair |
| [Stochastic growth](natsci/biology/population/stochastic_growth.md) | Population growth in a fluctuating environment and with demographic noise |
| [Demography](natsci/biology/population/demography.md) | Quantities built on matrix population models beyond the dominant eigenpair: lifetimes and the net reproductive rate, the damping ratio, transient amplification, the Euler-Lotka life table, a decomposition of growth-rate differences, derivatives of the growth rate with respect to parameters, and growth and extinction risk in a random environment |
| [Age-structured populations](natsci/biology/population/age_structured.md) | Continuous age structure: the McKendrick-von Foerster equation with births at age 0 and density-dependent mortality or fecundity, solved on a diagonal age-time grid |
| [Birth-death populations](natsci/biology/population/birth_death.md) | Demographic stochasticity: exact theory for populations of discrete individuals |
| [Community ecology](natsci/biology/population/community.md) | Community ecology and adaptive dynamics |
| [Count-based viability analysis](natsci/biology/population/count_pva.md) | Count-based population viability analysis with observation error |
| [Integral projection models](natsci/biology/population/ipm.md) | Integral projection models and integrodifference equations |
| [Host-parasitoid models](natsci/biology/population/parasitoid.md) | Host-parasitoid and coupled-patch models in discrete time |
| [Vital rates to projection](natsci/biology/population/vital_rates.md) | From individual data to a population projection |
| [Chain dynamics](natsci/biology/biomechanics/chain.md) | Planar serial multibody dynamics for limbs |
| [Legged locomotion](natsci/biology/biomechanics/locomotion.md) | Legged-locomotion templates |
| [Smooth muscle curves](natsci/biology/biomechanics/millard.md) | Smooth muscle curves built from quintic Bezier pieces |
| [Hill-type muscle](natsci/biology/biomechanics/muscle.md) | A Hill-type muscle-tendon unit in closed form: the active force-length, passive force-length, force-velocity and tendon force-length curves, activation dynamics, the isometric force of a unit held at a fixed length, and a Runge-Kutta simulation of activation and tendon force through time |
| [Muscle-driven limbs](natsci/biology/biomechanics/musculoskeletal.md) | A muscle-driven limb |
| [Soft tissue mechanics](natsci/biology/biomechanics/tissue.md) | Finite-strain mechanics of soft biological tissue |
| [Ionization](natsci/biology/biophysics/ionization.md) | Acid-base ionization of molecules with many ionizable groups, batched over molecules and pH values: net charge, buffer capacity and isoelectric point from the pK values of the groups, and the group tables of protein sequences |
| [Proton linkage](natsci/biology/biophysics/linkage.md) | Proton linkage: how the binding of protons to a molecule shifts the equilibrium between two forms of it |
| [Membrane potentials](natsci/biology/biophysics/membrane.md) | The voltage at which an ion is in balance across a membrane, for one ion or for many ions and cells at once |
| [Constraint-based metabolism](natsci/biology/metabolism/constraint_based.md) | Constraint-based analysis of a metabolic network at steady state, `S v = 0` with flux bounds: the flux distribution that maximises an objective, the range of each flux among near-optimal solutions, the effect of removing each reaction, the elementary flux modes, and uniform samples of the feasible fluxes |
| [Metabolic control analysis](natsci/biology/metabolism/control.md) | Metabolic control analysis of a network at steady state: elasticities of the rates, conservation laws, the steady state for any rate law, the control coefficients of concentrations and fluxes over the reaction rates, and the response of the steady state to parameters |
| [Pathway thermodynamics](natsci/biology/metabolism/pathway_thermodynamics.md) | Thermodynamic limits on metabolic pathways |
| [Reaction-diffusion](natsci/biology/spatial/reaction_diffusion.md) | Reaction-diffusion systems on one-, two- and three-dimensional grids of cell centres with periodic, no-flux or fixed-value boundaries: the grid, the Laplacian, and a Runge-Kutta integrator of `du/dt = D lap(u) + f(u)`, all batched over lanes and species |
| [Turing instability](natsci/biology/spatial/turing.md) | Diffusion-driven (Turing) instability of a homogeneous steady state of a reaction-diffusion system: the conditions and the band of unstable wavenumbers for two species, the growth rate of each wavenumber, and the count of growing modes for any number of species |
| [Enzyme progress-curve fitting](natsci/biology/systems/enzyme_fitting.md) | Fitting enzyme progress curves: the substrate concentration measured over time at several starting levels, fitted together for the Michaelis-Menten constants, with or without product inhibition, with confidence intervals |
| [The ideal gas](natsci/physics/thermo/ideal_gas.md) | The ideal gas: the pressure, volume, temperature and amount relations, the gas constant, heat capacities and the speed of sound of a calorically perfect gas, the first law of thermodynamics, and the heat, work and stored energy along constant-volume, constant-pressure, isothermal and adiabatic paths |
| [Species thermodynamics](natsci/physics/thermo/species.md) | Thermodynamic properties of gas species from seven-coefficient polynomials: heat capacity, enthalpy, entropy and Gibbs energy, per mole or per kilogram, for many species and temperatures in one call |
| [Orbits](natsci/physics/astro/orbits.md) | Two-body orbits: conversion between position and velocity and the classical orbital elements, the constants of the motion, the anomalies and Kepler's equation, exact propagation in time, and the transfer orbit between two positions (Lambert's problem) |
| [Gravitating bodies](natsci/physics/mechanics/bodies.md) | Point masses attracting each other: the state of one or many systems of bodies, their centre of mass, momenta, energies and angular momentum, the gravitational acceleration, and the leapfrog step that follows the motion in time |
| [Lagrangian and Hamiltonian mechanics](natsci/physics/mechanics/variational.md) | Mechanics from an energy function: the state of a system as coordinates with velocities or momenta, the equations of motion that follow from a Lagrangian or a Hamiltonian by automatic differentiation, and a symplectic step that follows the motion with the energy held close to its starting value |
| [Quantum states and operators](natsci/physics/quantum/states.md) | States and operators of quantum systems: building kets, operators and sparse operators; norms, inner products and probabilities; observables and their expectation values; spectra and ground states; purity, entropy and fidelity; and the product and partial trace of composite systems |
| [Quantum dynamics](natsci/physics/quantum/evolution.md) | Quantum dynamics: the evolution operator of a Hamiltonian, the Schrodinger equation for a state (constant, time-dependent and sparse Hamiltonians), noise channels from Kraus operators, and the Lindblad master equation for open systems |
| [Incompressible flow](natsci/physics/fluids/flow.md) | Incompressible flow on periodic and box grids: a flow state, the diagnostics of a velocity field, the momentum equation, the projection that keeps the flow free of divergence, and the time steppers that run it |
| [Flow boundary conditions](natsci/physics/fluids/bounds.md) | Boundary conditions of a flow in a box: walls that stick or slide, openings with a given velocity or a given pressure, and the collection of one rule for every face that the box-grid functions take |
| [Large-eddy simulation](natsci/physics/fluids/les.md) | Large-eddy simulation: eddy-viscosity closures (Smagorinsky, WALE and the dynamic Smagorinsky model) for the incompressible solver, the subgrid dissipation they remove, and a time step that applies them |
| [Reynolds-averaged turbulence models](natsci/physics/fluids/rans.md) | Reynolds-averaged turbulence models (Spalart-Allmaras and k-omega SST): the mean flow of a turbulent channel, the transported variables of a model, its eddy viscosity, and a time step coupled to it |
| [Compressible gas dynamics](natsci/physics/fluids/gas.md) | Compressible flow of an ideal gas: the conserved state, the primitive variables read from it, viscous stress and heat flux, the rate of change and the stability limits, and the time steppers, on periodic grids and on box grids with boundary rules |
| [Compressible flow boundary rules](natsci/physics/fluids/gasbounds.md) | Boundary rules for compressible flow in a box: walls (at rest or moving, insulating, at a temperature or with a heat flux), closed and open ends, inflow from a stagnation state or a prescribed flow, fixed and non-reflecting far-field states, a blend of two rules along a face, and the collection of the rules of all faces |
| [Spectral tools on periodic grids](natsci/common/spatial/spectral.md) | Fourier tools for periodic grids: the one-sided transform of a real field and its inverse, the eigenvalues of the discrete Laplacian on the spectrum, and a direct Poisson solver that needs no iteration |
| [Adsorption and surface reactions](natsci/chemistry/surface.md) | Adsorption and heterogeneous catalysis: the Langmuir, Freundlich, Sips, Temkin and BET isotherms, the BET fit and the surface area it gives, the isosteric heat of adsorption, and the rates of surface reactions between adsorbed species and between an adsorbed and a gas-phase species |
| [Crystallization](natsci/chemistry/crystallization.md) | Crystallization: classical nucleation theory (the critical nucleus, its barrier and the rate of nucleation), Johnson-Mehl-Avrami-Kolmogorov transformation kinetics and their fit, and the continuous mixed-suspension crystallizer in its moment form, its closed-form steady state and its full size distribution |
| [Polymers](natsci/chemistry/polymers.md) | Polymers: the averages of a chain-length distribution, the composition of a copolymer, the coexisting phases of a polymer solution and the force-extension curve of a stiff chain |
| [Step-growth polymerization](natsci/chemistry/step_growth.md) | Step-growth polymerization: the conversion of a second-order reaction, the rates of a reversible condensation that gives off a small molecule, and the sol and gel fractions of a branched polymer |
| [Rate theory](natsci/chemistry/rate_theory.md) | Rate theories: the partition functions of translation, rotation and vibration, transition-state theory with its tunnelling corrections and the Eyring analysis, collision theory, and unimolecular reactions in RRKM theory with the strong-collision and weak-collision treatments of the pressure dependence, with the densities of states and the hindered internal rotor |
| [Reactor paths](natsci/chemistry/reactor.md) | The state of a closed reacting vessel through time, and the ignition delay read from it |
| [Compressible flow of a mixture](natsci/physics/fluids/gasspecies.md) | Gas dynamics of a mixture of species on a periodic grid: the gas state joined to the partial density of every species, the diffusion of the species with the mixture-averaged coefficients of the transport data, and the time steppers that carry both, with the species kept between zero and one |
| [Compressible reacting flow](natsci/physics/fluids/gasreacting.md) | Gas dynamics with chemical reactions on a periodic grid: the state of a reacting mixture built from the temperature and the composition or from the conserved variables, its temperature, pressure and speed of sound from the species' thermodynamic data, and the reaction source terms with a stiff integrator for the chemistry of a step |

The reference is being expanded family by family; the user guide covers the rest of the natural sciences.

```{toctree}
:maxdepth: 3
:hidden:

natsci/biology/population/delay
natsci/biology/biomechanics/hemodynamics
natsci/biology/population/growth
natsci/biology/population/maps
natsci/biology/population/structured
natsci/biology/population/stochastic_growth
natsci/biology/population/demography
natsci/biology/population/age_structured
natsci/biology/population/birth_death
natsci/biology/population/community
natsci/biology/population/count_pva
natsci/biology/population/ipm
natsci/biology/population/parasitoid
natsci/biology/population/vital_rates
natsci/biology/biomechanics/chain
natsci/biology/biomechanics/locomotion
natsci/biology/biomechanics/millard
natsci/biology/biomechanics/muscle
natsci/biology/biomechanics/musculoskeletal
natsci/biology/biomechanics/tissue
natsci/biology/biophysics/ionization
natsci/biology/biophysics/linkage
natsci/biology/biophysics/membrane
natsci/biology/metabolism/constraint_based
natsci/biology/metabolism/control
natsci/biology/metabolism/pathway_thermodynamics
natsci/biology/spatial/reaction_diffusion
natsci/biology/spatial/turing
natsci/biology/systems/enzyme_fitting
natsci/physics/thermo/ideal_gas
natsci/physics/thermo/species
natsci/physics/astro/orbits
natsci/physics/mechanics/bodies
natsci/physics/mechanics/variational
natsci/physics/quantum/states
natsci/physics/quantum/evolution
natsci/physics/fluids/flow
natsci/physics/fluids/bounds
natsci/physics/fluids/les
natsci/physics/fluids/rans
natsci/physics/fluids/gas
natsci/physics/fluids/gasbounds
natsci/common/spatial/spectral
natsci/chemistry/surface
natsci/chemistry/crystallization
natsci/chemistry/polymers
natsci/chemistry/step_growth
natsci/chemistry/rate_theory
natsci/chemistry/reactor
natsci/physics/fluids/gasspecies
natsci/physics/fluids/gasreacting
```
