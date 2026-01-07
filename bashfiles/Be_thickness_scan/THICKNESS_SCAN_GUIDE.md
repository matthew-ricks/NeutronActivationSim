# Be Target Thickness Scan - User Guide

## Overview
The simulation now supports scanning through different Be target thicknesses to study neutron production as a function of target thickness.
The only elements present in this version of the simulation are the beam and a solid Be disk with a slightly larger radius than the Beam and a variable thickness

## Changes Made

### 1. New Global Variables (MyGlobals.hh/cc)
- `targetThicknessMM`: Be target thickness in millimeters (default: 1.0 mm)
- `enableVisualization`: Enable/disable VRML visualization (default: true)
- `outputDirectory`: Output directory for data files (default: "/home/mttricks/NeutronActivationSim/data")

### 2. Updated Program Usage
```bash
./build/Nactivation <run_number> <beam_energy_MeV> [target_thickness_mm] [--no-vis]
```

**Parameters:**
- `run_number`: Run identifier for output files (required)
- `beam_energy_MeV`: Monoenergetic deuteron beam energy in MeV (required)
- `target_thickness_mm`: Be target thickness in mm (optional, default: 1.0)
- `--no-vis`: Disable visualization preview (optional flag)

**Examples:**
```bash
# Run with default 1.0 mm thickness and visualization
./build/Nactivation 1 8.0

# Run with 50 µm (0.050 mm) thickness, no visualization
./build/Nactivation 1 8.0 0.050 --no-vis

# Run with 500 µm (0.5 mm) thickness with visualization
./build/Nactivation 1 8.0 0.5
```

### 3. Output File Naming
Output files now include thickness in the filename:
```
neutron_production_thickness_<XXX>um_run_<N>.csv
```

Examples:
- `neutron_production_thickness_50um_run_1.csv`
- `neutron_production_thickness_100um_run_2.csv`
- `neutron_production_thickness_1000um_run_5.csv`

## Thickness Scan Script

### Usage
```bash
cd /home/mttricks/NeutronActivationSim
./thickness_scan.sh
```

### Scan Parameters (editable in script)
- **Thickness range**: 10 µm to 1000 µm
- **Step size**: 10 µm
- **Runs per thickness**: 10 runs for statistics
- **Beam energy**: 8.0 MeV (adjustable)
- **Visualization**: Disabled for batch processing
- **Output directory**: `/home/mttricks/NeutronActivationSim/data/target_thickness_scan`

### What the Script Does
1. Loops through thicknesses from 10 µm to 1000 µm in 10 µm steps (100 thickness points)
2. For each thickness, performs 10 independent runs
3. Total simulations: 100 thicknesses × 10 runs = 1000 simulations
4. Automatically moves output files to the scan directory
5. Displays progress and elapsed time

### Customizing the Scan
Edit the following variables in `thickness_scan.sh`:
```bash
BEAM_ENERGY=8.0              # Beam energy in MeV
NUM_RUNS=10                  # Runs per thickness
START_THICKNESS_UM=10        # Start thickness in µm
END_THICKNESS_UM=1000        # End thickness in µm
STEP_THICKNESS_UM=10         # Step size in µm
```

### Output Organization
All scan data files are saved in:
```
/home/mttricks/NeutronActivationSim/data/target_thickness_scan/
```

Files are named with thickness and run number:
```
neutron_production_thickness_10um_run_1.csv
neutron_production_thickness_10um_run_2.csv
...
neutron_production_thickness_1000um_run_10.csv
```

## Test Script
A quick test script is provided to verify functionality:
```bash
./test_thickness_scan.sh
```

This runs just 2 simulations with different thicknesses to ensure everything works correctly.

## Visualization Control
- **With visualization** (default): Generates VRML preview files showing first 1000 events
- **Without visualization** (`--no-vis` flag): Skips visualization, faster for batch processing

The thickness scan script automatically disables visualization for efficiency.

## Notes
- The simulation uses a collimated monoenergetic deuteron beam (10 mm radius)
- Target is a solid Be-9 disk (1 inch diameter)
- All other geometry has been simplified
- Thickness can be set to any positive value in millimeters
