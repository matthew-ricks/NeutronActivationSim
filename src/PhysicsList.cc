#include "PhysicsList.hh"
#include "MyGlobals.hh"

// --- EM & decay ---
#include "G4DecayPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4EmExtraPhysics.hh"              // gamma-nuclear, muon-nuclear reactions

// --- Hadronic: LEND-based elastic + QGSP_BIC_AllHP inelastic ---
#include "G4HadronElasticPhysicsLEND.hh"    // LEND elastic for neutrons
#include "G4HadronPhysicsShieldingLEND.hh"  // (kept include in case of future switch)
#include "G4HadronPhysicsQGSP_BIC_AllHP.hh" // Inelastic with ParticleHP for light ions
#include "G4StoppingPhysics.hh"
#include "G4NeutronTrackingCut.hh"

// --- ParticleHP manager (Geant4 11.x) ---
#include "G4ParticleHPManager.hh"           // Central manager for all ParticleHP physics

// --- Ions ---
#include "G4IonPhysicsXS.hh"                // Ion physics with XS (recommended in G4 11.x)
#include "G4IonElasticPhysics.hh"           // Elastic scattering for light ions including deuterons

// Utils
#include "G4SystemOfUnits.hh"

PhysicsList::PhysicsList() : G4VModularPhysicsList() {

    // ========== ParticleHP Configuration (Geant4 11.4+) ==========
    // Get the ParticleHP manager instance to configure high-precision physics.
    G4ParticleHPManager* hpManager = G4ParticleHPManager::GetInstance();

    // Produce fission fragments (important for accurate neutron multiplicity)
    hpManager->SetProduceFissionFragments(true);

    // Use Wendt fission model for improved fission fragment distributions
    hpManager->SetUseWendtFissionModel(true);

    // Do not adjust final state: keeps original kinematics from data tables
    // (more faithful to evaluated data, may slightly violate conservation)
    hpManager->SetDoNotAdjustFinalState(false);

    // Skip missing isotopes: if data is missing, skip rather than crash
    hpManager->SetSkipMissingIsotopes(true);

    // Use NRESP71 model for improved (n,n') reactions on Carbon
    hpManager->SetUseNRESP71Model(true);

    G4cout << "PhysicsList: ParticleHP configured for high-precision neutron physics" << G4endl;

    // ========== EM & Decays ==========
    RegisterPhysics(new G4DecayPhysics());
    RegisterPhysics(new G4EmStandardPhysics_option4());

    // EmExtra with LEND gamma-nuclear enabled
    G4EmExtraPhysics* emExtra = new G4EmExtraPhysics();
    // LEND gamma-nuclear tables do not cover Be-9 well at a few MeV, which can
    // lead to "No HadronicInteraction found". Use the default gamma-nuclear
    // models instead of LEND for stability.
    emExtra->LENDGammaNuclear(false);
    RegisterPhysics(emExtra);

    // ========== Hadronic (LEND-based) ==========
    // LEND elastic for neutrons - uses Livermore Evaluated Nuclear Data
    // Requires G4LENDDATA environment variable pointing to LEND data.
    G4cout << "PhysicsList: Using LEND for neutron elastic scattering" << G4endl;
    RegisterPhysics(new G4HadronElasticPhysicsLEND());

    // Inelastic: use QGSP_BIC_AllHP (ParticleHP for n,p,d,t,He3,alpha)
    G4cout << "PhysicsList: Using G4HadronPhysicsQGSP_BIC_AllHP for hadronic inelastic" << G4endl;
    RegisterPhysics(new G4HadronPhysicsQGSP_BIC_AllHP());

    // Ion physics with evaluated cross-sections (for p, d, t, He3, alpha)
    RegisterPhysics(new G4IonPhysicsXS());

    // Stopping physics (muons/ions at rest, etc.)
    RegisterPhysics(new G4StoppingPhysics());

    // Tracking cut for very slow neutrons (prevents infinite tracking of thermal neutrons)
    RegisterPhysics(new G4NeutronTrackingCut());

    // ========== Ions ==========
    // Elastic scattering for light ions (d, t, He3, alpha)
    RegisterPhysics(new G4IonElasticPhysics());

    SetVerboseLevel(0);
}

void PhysicsList::SetCuts() {
    // Default cuts are fine for hadronic production; you can tighten EM cuts if needed.
    SetCutsWithDefault();
}