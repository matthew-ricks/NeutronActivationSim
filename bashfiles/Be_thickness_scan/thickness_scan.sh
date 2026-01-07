#!/bin/bash

# Thickness scan script for Be target activation simulation
# Scans from 10 µm to 1000 µm in steps of 10 µm
# Performs 10 runs per thickness for statistics

# Configuration
EXECUTABLE="./build/Nactivation"
OUTPUT_DIR="/home/mttricks/NeutronActivationSim/data/Be_thickness_scan"
BEAM_ENERGY=8.0  # MeV
NUM_RUNS=10
START_THICKNESS_UM=10
END_THICKNESS_UM=1000
STEP_THICKNESS_UM=10

# Check if executable exists
if [ ! -f "$EXECUTABLE" ]; then
    echo "Error: Executable not found: $EXECUTABLE"
    echo "Please build the project first with 'cd build && make'"
    exit 1
fi

# Create output directory if it doesn't exist
mkdir -p "$OUTPUT_DIR"

echo "========================================"
echo "Be Target Thickness Scan"
echo "========================================"
echo "Beam energy: ${BEAM_ENERGY} MeV"
echo "Thickness range: ${START_THICKNESS_UM} - ${END_THICKNESS_UM} µm"
echo "Step size: ${STEP_THICKNESS_UM} µm"
echo "Runs per thickness: ${NUM_RUNS}"
echo "Output directory: ${OUTPUT_DIR}"
echo "Visualization: disabled"
echo "========================================"
echo ""

# Calculate total number of simulations
NUM_THICKNESSES=$(( (END_THICKNESS_UM - START_THICKNESS_UM) / STEP_THICKNESS_UM + 1 ))
TOTAL_SIMS=$(( NUM_THICKNESSES * NUM_RUNS ))
CURRENT_SIM=0

# Record start time
START_TIME=$(date +%s)

# Loop over thicknesses
for thickness_um in $(seq $START_THICKNESS_UM $STEP_THICKNESS_UM $END_THICKNESS_UM); do
    thickness_mm=$(echo "scale=6; $thickness_um / 1000.0" | bc)
    
    echo "----------------------------------------"
    echo "Processing thickness: ${thickness_um} µm (${thickness_mm} mm)"
    echo "----------------------------------------"
    
    # Loop over runs for this thickness
    for run in $(seq 1 $NUM_RUNS); do
        CURRENT_SIM=$((CURRENT_SIM + 1))
        
        # Calculate progress percentage
        PROGRESS=$(echo "scale=1; 100 * $CURRENT_SIM / $TOTAL_SIMS" | bc)
        
        echo -n "  Run ${run}/${NUM_RUNS} (Overall: ${CURRENT_SIM}/${TOTAL_SIMS}, ${PROGRESS}%) ... "
        
        # Run simulation with no visualization
        $EXECUTABLE $run $BEAM_ENERGY $thickness_mm --no-vis > /dev/null 2>&1
        
        if [ $? -eq 0 ]; then
            echo "✓ done"
        else
            echo "✗ FAILED"
            echo "Error running: $EXECUTABLE $run $BEAM_ENERGY $thickness_mm --no-vis"
        fi
    done
    
    # Move output files to thickness scan directory
    echo "  Moving output files to scan directory..."
    mv /home/mttricks/NeutronActivationSim/data/neutron_production_thickness_${thickness_um}um_*.csv "$OUTPUT_DIR/" 2>/dev/null
    
    echo ""
done

# Calculate elapsed time
END_TIME=$(date +%s)
ELAPSED=$((END_TIME - START_TIME))
HOURS=$((ELAPSED / 3600))
MINUTES=$(((ELAPSED % 3600) / 60))
SECONDS=$((ELAPSED % 60))

echo "========================================"
echo "Scan complete!"
echo "Total simulations: ${TOTAL_SIMS}"
echo "Elapsed time: ${HOURS}h ${MINUTES}m ${SECONDS}s"
echo "Output files saved in: ${OUTPUT_DIR}"
echo "========================================"
