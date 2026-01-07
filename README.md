# Neutron Activation Simulation

Geant4-based simulation of deuteron-induced neutron production in Be-9 targets for neutron activation analysis.

## Overview

This simulation studies neutron production from 8 MeV deuteron bombardment of Be-9 targets with variable thickness. The code has been simplified to focus on:
- Monoenergetic, collimated deuteron beam (10 mm radius)
- Solid Be-9 target disk (1 inch diameter, variable thickness)
- Configurable target thickness for parametric studies

## Features

- **Variable Target Thickness**: Target thickness can be set as a command-line parameter
- **Batch Scanning**: Automated scripts for thickness parameter sweeps
- **Optional Visualization**: VRML visualization can be disabled for faster batch processing
- **Multithreaded**: Utilizes all available CPU cores
- **Comprehensive Output**: Neutron production tracking with position, energy, and direction

## Building

### Requirements
- Geant4 11.4.0
- CMake 3.10+
- C++17 compiler (GCC 9.4+ or equivalent)

### Compile
```bash
cd build
CC=/usr/bin/gcc CXX=/usr/bin/g++ cmake ..
make -j$(nproc)
```

## Usage

### Single Run
```bash
./build/Nactivation <run_number> <beam_energy_MeV> [target_thickness_mm] [--no-vis]
```

**Parameters:**
- `run_number`: Run identifier (integer)
- `beam_energy_MeV`: Deuteron beam energy in MeV
- `target_thickness_mm`: (Optional) Target thickness in mm (default: 1.0)
- `--no-vis`: (Optional) Disable visualization

**Examples:**
```bash
# Default 1.0 mm thickness with visualization
./build/Nactivation 1 8.0

# 50 µm thickness, no visualization
./build/Nactivation 1 8.0 0.050 --no-vis

# 500 µm thickness with visualization
./build/Nactivation 1 8.0 0.5
```

### Thickness Scan
Automated scanning from 10 µm to 1000 µm:
```bash
./thickness_scan.sh
```

This performs 10 runs at each thickness point for statistical analysis. Configure scan parameters by editing the script variables.

## Output Files

Neutron production data saved as CSV:
```
neutron_production_thickness_<XXX>um_run_<N>.csv
```

Each file contains neutron tracking data:
- Track ID, step index
- Position (x, y, z) in mm
- Energy in MeV
- Direction (dx, dy, dz)
- Volume name

## Analysis

Analysis notebooks are provided in `analysis/`:
- Load and process thickness scan data
- Calculate neutron yields (neutrons/deuteron)
- Generate plots with error bars
- Export summary statistics

## Project Structure

```
NeutronActivationSim/
├── build/              # Build directory
├── include/            # Header files
│   ├── DetectorConstruction.hh
│   ├── PrimaryGeneratorAction.hh
│   ├── MyGlobals.hh
│   └── ...
├── src/                # Source files
│   ├── main.cc
│   ├── DetectorConstruction.cc
│   ├── PrimaryGeneratorAction.cc
│   └── ...
├── analysis/           # Analysis notebooks
├── data/               # Output data (gitignored)
├── thickness_scan.sh   # Batch scan script
└── CMakeLists.txt      # Build configuration
```

## Configuration

Global simulation parameters in `src/MyGlobals.cc`:
- `numParticles`: Number of histories per run (default: 1e5)
- `monoEnergyMeV`: Beam energy (default: 8.0 MeV)
- `targetThicknessMM`: Target thickness (default: 1.0 mm)
- `enableVisualization`: Enable/disable VRML output

## Physics

- Physics list: QGSP_BIC_AllHP
- High-precision neutron physics with ParticleHP
- LEND library for neutron elastic scattering
- Isotope-specific Be-9 target composition

## License

This simulation code is provided for research purposes.
