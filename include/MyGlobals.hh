#ifndef MYGLOBALS_HH
#define MYGLOBALS_HH

#include "globals.hh"
#include <string>

// the number of particles
extern G4int numParticles; 

// Monoenergetic beam energy (MeV)
extern G4double monoEnergyMeV;

// Be target thickness (mm)
extern G4double targetThicknessMM;

// Enable/disable visualization
extern G4bool enableVisualization;

// Output directory for data files
extern std::string outputDirectory;

#endif