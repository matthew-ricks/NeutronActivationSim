#include "PrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include "MyGlobals.hh"
#include <cmath>

PrimaryGeneratorAction::PrimaryGeneratorAction()
    : G4VUserPrimaryGeneratorAction(),
      fParticleGun(new G4ParticleGun(1)) {

    auto deuteron = G4ParticleTable::GetParticleTable()->FindParticle("deuteron");
    fParticleGun->SetParticleDefinition(deuteron);
    
    // Beam starts at origin
    fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));
    
    // Collimated beam along +z axis
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
    
    G4cout << "Monoenergetic deuteron beam: " << monoEnergyMeV << " MeV" << G4endl;
    G4cout << "Collimated beam with 10 mm radius" << G4endl;
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() {
    delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event) {
    // Set monoenergetic beam energy
    fParticleGun->SetParticleEnergy(monoEnergyMeV * MeV);
    
    // Generate random position within 10mm radius circle at z=0
    const G4double beamRadius = 10.0 * mm;
    const G4double r = beamRadius * std::sqrt(CLHEP::RandFlat::shoot());
    const G4double phi = CLHEP::RandFlat::shoot(0., 2.*CLHEP::pi);
    
    const G4double x = r * std::cos(phi);
    const G4double y = r * std::sin(phi);
    
    fParticleGun->SetParticlePosition(G4ThreeVector(x, y, 0.));
    
    // Collimated beam direction (straight along +z)
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
    
    fParticleGun->GeneratePrimaryVertex(event);
}