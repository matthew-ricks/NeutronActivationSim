#include "DetectorConstruction.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"
#include "G4Element.hh"
#include "G4Isotope.hh"
#include "MyGlobals.hh"

DetectorConstruction::DetectorConstruction() : G4VUserDetectorConstruction() {}
DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct() {
    G4NistManager* nist = G4NistManager::Instance();

    // --- Perfect vacuum (Galactic) -----------------------------------------
    G4Material* vacuum = nist->FindOrBuildMaterial("G4_Galactic");

    // --- World volume -------------------------------------------------------
    const G4double world_half_size = 1.0 * m;  // 1m x 1m x 1m world
    auto* worldBox = new G4Box("World", world_half_size, world_half_size, world_half_size);
    auto* worldLog = new G4LogicalVolume(worldBox, vacuum, "World");
    auto* worldPhys = new G4PVPlacement(
        0, G4ThreeVector(), worldLog, "World", 0, false, 0, true);

    // --- 9Be target geometry: 1 in dia disk, variable thickness (solid disk) --------
    const G4double target_radius      = (25.4 * mm) / 2.0;   // 1 inch diameter -> 12.7 mm radius
    const G4double target_thickness   = targetThicknessMM * mm;  // Use global variable
    const G4double target_z_position  = (39.0 * mm) + (target_thickness / 2.0);

    // Create Be-9 isotope and material
    auto* isotopeBe9 = new G4Isotope("Be9", 4, 9, 9.01218 * g/mole);
    auto* Be9 = new G4Element("Beryllium-9", "Be9", 1);
    Be9->AddIsotope(isotopeBe9, 100. * perCent);

    auto* target_composition = new G4Material("Beryllium9", 1.848 * g/cm3, 1);
    target_composition->AddElement(Be9, 1);

    // Create solid target disk (no hole)
    auto* targetTube = new G4Tubs("BeTarget",
                                  0.0,              // inner radius (solid disk)
                                  target_radius,     // outer radius
                                  target_thickness / 2.0,
                                  0.0 * deg, 360.0 * deg);

    auto* targetLog = new G4LogicalVolume(targetTube, target_composition, "BeTarget");

    new G4PVPlacement(0,
                      G4ThreeVector(0, 0, target_z_position),
                      targetLog,
                      "BeTarget",
                      worldLog,
                      false,
                      0,
                      true);

    G4cout << "Be target: radius = " << target_radius/mm
           << " mm, thickness = " << target_thickness/mm 
           << " mm, z-position = " << target_z_position/mm << " mm" << G4endl;

    return worldPhys;
}