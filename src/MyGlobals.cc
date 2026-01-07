#include "MyGlobals.hh"

// define the number of particles in the simulation
G4int numParticles = 1e5; // total number of histories

// Monoenergetic beam energy (MeV)
G4double monoEnergyMeV = 8.0;

// Be target thickness (mm)
G4double targetThicknessMM = 1.0;

// Enable/disable visualization
G4bool enableVisualization = true;

// Output directory for data files
std::string outputDirectory = "/home/mttricks/NeutronActivationSim/data";

