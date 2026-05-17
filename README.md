# relsim

Geant4 simulation of the MIT 8.13 Junior Lab relativistic dynamics experiment. Models a Sr-90/Y-90 beta source inside a spherical magnet spectrometer with a momentum-selecting slit, velocity selector, and PIN diode detector.

## Experiment

The apparatus measures the relations between energy, momentum, and velocity of relativistic electrons. A Sr-90/Y-90 source emits beta electrons into a uniform vertical magnetic field inside a spherical magnet. The electrons follow circular orbits whose radius depends on momentum. A narrow slit at the 90° position selects a momentum band, and a crossed-field velocity selector at 180° filters by velocity. A PIN diode detects the selected electrons.

Reference: MIT Department of Physics, *Relativistic Dynamics: The Relations Among Energy, Momentum, and Velocity of Electrons and the Measurement of e/m* (8.13x Junior Lab).

## Requirements

- [Geant4](https://geant4.web.cern.ch/) 11.x (built with Qt visualization)
- CMake 3.16+
- Python 3 with `numpy`, `matplotlib` (optional, for plotting)

## Build and Run

The `run.sh` script builds and runs in one step:

```bash
# ./run.sh [-B gauss] [-V volts] [-N events] [-m mode]
./run.sh                                    # defaults: B=101.3G, V=3800V, N=10M, non-uniform
./run.sh -B 120 -V 4500 -N 50000000        # custom B, V, N
./run.sh -m uniform                         # uniform field (no corrections)
./run.sh -m non-uniform                     # non-uniform field from non-uniform/ folder
```

`-B` sets the field **at the momentum slit** (R=20.3cm, φ=0°, z=0). For non-uniform fields, the nominal Bz is automatically adjusted so the field at the slit matches the specified value.

`-m` controls the field mode:
- `uniform` — perfectly uniform field everywhere
- Any other string — treated as a folder name containing `varying_R.csv`, `varying_phi.csv`, `varying_z.csv` with measured B field data. The data is linearly interpolated to produce a spatially varying field.

**Interactive** (with visualization):
```bash
build/relsim
```

## Manual Build

```bash
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/expat" ..
make -j$(nproc)
```

On macOS with Homebrew:
```bash
cmake -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/expat" ..
```

## UI Commands

| Command | Description |
|---|---|
| `/B5/field/slitValue <val> <unit>` | Set B at the slit location (adjusts nominal for corrections) |
| `/B5/field/value <val> <unit>` | Set nominal B directly |
| `/B5/field/voltage <val> <unit>` | Set velocity selector voltage |
| `/B5/field/corrections <folder>` | Load non-uniformity data from folder |
| `/B5/field/uniform <true/false>` | Toggle uniform vs corrected field |

## Geometry

All coordinates relative to the source at the origin. B field along +z.

| Component | Position | Description |
|---|---|---|
| Source | (1mm, 0, 0) | Sr-90/Y-90 beta emitter, ±45° cone about +x |
| Back wall | x = 0 plane | Blocks -x hemisphere, VS entrance gap at y = 2ρ |
| Momentum slit | (ρ, ρ, 0) | 8mm × 32mm opening in aluminum wall at 90° |
| Slit detector | just past slit | Thin vacuum scoring plane |
| VS plates | x = 0 to -10cm, y = 2ρ | Two aluminum plates, 1.8mm gap, E field between |
| VS exit detector | x = -10cm, y = 2ρ | Thin vacuum scoring plane |
| PIN diode | after VS exit | 300μm silicon, spans VS gap |

The orbit radius for the nominal field is ρ = 20.3 cm. The world is a thin slab (±2.5 cm in z) modeling the flat vacuum chamber.

## Magnetic Field

The field supports two modes:

- **Uniform**: constant Bz everywhere
- **Non-uniform**: Bz modulated by measured correction factors loaded from CSV files. The correction is a product of independent R, φ, and z factors:

  `Bz(r) = B_nominal × corr_R(R) × corr_φ(φ) × corr_z(|z|)`

  where (R, φ, z) are cylindrical coordinates relative to the magnet center at (0, ρ, 0). φ = 0 at the slit, positive toward the detector, negative toward the source.

### Correction data format

Each CSV file has two columns with a header row. Duplicate coordinates are averaged and values are normalized by 100G:

```
R,B
20.9,101.8
15.4,102.8
...
```

## Beta Spectrum

Electrons are sampled from the allowed beta decay spectrum:

N(K) ∝ p · E · (Q − K)²

where K is kinetic energy, E = K + mc², p = √(E² − (mc²)²), and Q is the endpoint energy. Sr-90 (Q = 0.546 MeV) and Y-90 (Q = 2.27 MeV) are sampled with equal probability (secular equilibrium). Sampling uses rejection method.

## Output Histograms

Batch runs produce CSV files with Geant4 histogram format:

| File | Contents |
|---|---|
| `relsim_h1_pSlit.csv` | Momentum at slit (MeV/c) |
| `relsim_h1_betaSlit.csv` | β = v/c at slit |
| `relsim_h1_pVS.csv` | Momentum at VS exit |
| `relsim_h1_betaVS.csv` | β at VS exit |
| `relsim_h1_betaPIN.csv` | β at PIN diode |
| `relsim_h1_ekinPIN.csv` | Kinetic energy at PIN diode (MeV) |

## File Structure

```
relsim.cc                   Main program
run.sh                      Build + run wrapper script
include/
  Constants.hh              Geometry and physics constants
  DetectorConstruction.hh   Spectrometer geometry
  MagneticField.hh          E+B field with runtime-loaded corrections
  PrimaryGeneratorAction.hh Beta source
  EventAction.hh            Event action hooks
  SteppingAction.hh         Scoring at slit/VS/PIN
  RunAction.hh              Histogram management
  ActionInitialization.hh   Action registration
src/
  (implementations of above)
non-uniform/
  varying_R.csv             Measured B vs radial distance
  varying_phi.csv           Measured B vs azimuthal angle
  varying_z.csv             Measured B vs vertical position
```
