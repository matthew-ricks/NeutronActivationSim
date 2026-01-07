#include "G4MTRunManager.hh"
#include "G4Threading.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "G4VisManager.hh"
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
#include "G4SystemOfUnits.hh"
#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"
#include "PhysicsList.hh"
#include "RunAction.hh"
#include "SteppingAction.hh"
#include "MyGlobals.hh"
#include "Randomize.hh"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

constexpr G4int kPreviewEventCount = 1e3;
constexpr char kVrmlDestDir[] = "/home/mttricks/NeutronActivationSim/data/";
constexpr char kVrmlBaseNamePrefix[] = "preview_run_";
const G4ThreeVector kCameraDirection(0.39, 0.73, 0.56);
const G4ThreeVector kCameraUp(-0.92, 0.3, 0.25);
constexpr G4double kCameraPosX = -845.61 * mm;
constexpr G4double kCameraPosY = -1568.93 * mm;
constexpr G4double kCameraPosZ = -1221.17 * mm;

void ConfigureVerbosity(G4UImanager* uiManager) {
    uiManager->ApplyCommand("/process/verbose       0");
    uiManager->ApplyCommand("/process/em/verbose    0");
    uiManager->ApplyCommand("/process/had/verbose   0");
    uiManager->ApplyCommand("/process/eLoss/verbose 0");
    uiManager->ApplyCommand("/run/printProgress 1000000");
}

void ConfigureGeant4DataEnvironment() {
    // Updated to Geant4 11.4.0 data directory
    constexpr char kDataRoot[] = "/home/mttricks/geant4/geant4-v11.4.0-build/data/";

    struct DataMapping {
        const char* variable;
        const char* subdirectory;
    };

    constexpr DataMapping mappings[] = {
        {"G4LEDATA",          "G4EMLOW8.8"},
        {"G4LEVELGAMMADATA", "PhotonEvaporation6.1.2"},
        {"G4RADIOACTIVEDATA", "RadioactiveDecay6.1.2"},
        {"G4NEUTRONHPDATA",  "G4NDL4.7.1"},
        {"G4PARTICLEXSDATA", "G4PARTICLEXS4.2"},
        {"G4PIIDATA",        "G4PII1.3"},
        {"G4REALSURFACEDATA","RealSurface2.2"},
        {"G4SAIDXSDATA",     "G4SAIDDATA2.0"},
        {"G4ABLADATA",       "G4ABLA3.3"},
        {"G4ENSDFSTATEDATA", "G4ENSDFSTATE3.0"},
        {"G4INCLDATA",       "G4INCL1.3"},
        {"G4PARTICLEHPDATA", "G4TENDL1.4"},
    };

    for (const auto& mapping : mappings) {
        const std::string fullPath = std::string(kDataRoot) + mapping.subdirectory;
        setenv(mapping.variable, fullPath.c_str(), 1);
    }
}

void ConfigureVrmlEnvironment(int runNumber) {
    setenv("G4VRMLFILE_DEST_DIR", kVrmlDestDir, 1);

    const std::string baseName = std::string(kVrmlBaseNamePrefix) + std::to_string(runNumber) + ".wrl";
    setenv("G4VRMLFILE_FILE_NAME", baseName.c_str(), 1);
    setenv("G4VRMLFILE_MAX_FILE_NUM", "1", 1);
}

G4RotationMatrix BuildCameraRotation() {
    const G4ThreeVector defaultDir(0., 0., -1.);
    const G4ThreeVector defaultUp(0., 1., 0.);

    G4ThreeVector targetDir = kCameraDirection.unit();
    G4ThreeVector projectedUp = kCameraUp - (kCameraUp.dot(targetDir)) * targetDir;
    if (projectedUp.mag2() == 0.) {
        projectedUp = G4ThreeVector(0., 1., 0.);
    }
    projectedUp = projectedUp.unit();

    G4RotationMatrix rotation;
    const G4ThreeVector axis = defaultDir.cross(targetDir);
    const G4double axisMag = axis.mag();
    if (axisMag < 1e-9) {
        if (defaultDir.dot(targetDir) < 0.) {
            rotation.rotateX(CLHEP::pi);
        }
    } else {
        rotation.rotate(std::acos(defaultDir.dot(targetDir)), axis / axisMag);
    }

    const G4ThreeVector tempUp = rotation * defaultUp;
    const G4ThreeVector desiredUp = projectedUp;
    const G4ThreeVector crossUp = tempUp.cross(desiredUp);
    const G4double sinAngle = crossUp.dot(targetDir);
    const G4double cosAngle = tempUp.dot(desiredUp);
    const G4double adjustment = std::atan2(sinAngle, cosAngle);
    rotation.rotate(adjustment, targetDir);

    return rotation;
}

void OverrideVrmlCamera(const std::string& filePath) {
    std::ifstream input(filePath);
    if (!input.is_open()) {
        return;
    }

    const G4RotationMatrix rotation = BuildCameraRotation();
    const CLHEP::HepAxisAngle axisAngle = rotation.axisAngle();
    G4ThreeVector axis(axisAngle.axis());
    G4double angle = axisAngle.delta();
    if (axis.mag2() == 0.) {
        axis = G4ThreeVector(0., 0., 1.);
    }

    std::ostringstream cameraBlock;
    cameraBlock << "#---------- CAMERA\n";
    cameraBlock << "Viewpoint {\n";
    cameraBlock << "    position " << kCameraPosX / mm << " " << kCameraPosY / mm << " " << kCameraPosZ / mm << "\n";
    cameraBlock << "    orientation " << axis.x() << " " << axis.y() << " " << axis.z() << " " << angle << "\n";
    cameraBlock << "}\n";

    std::ostringstream output;
    std::string line;
    bool replaced = false;
    while (std::getline(input, line)) {
        if (!replaced && line.find("Viewpoint") != std::string::npos) {
            output << cameraBlock.str();
            while (std::getline(input, line)) {
                if (line.find('}') != std::string::npos) {
                    break;
                }
            }
            replaced = true;
        } else {
            output << line << "\n";
        }
    }

    input.close();

    std::ofstream outputFile(filePath, std::ios::trunc);
    if (!outputFile.is_open()) {
        return;
    }
    outputFile << output.str();
}

std::string GetVrmlPreviewPath(int runNumber) {
    return std::string(kVrmlDestDir) + kVrmlBaseNamePrefix + std::to_string(runNumber) + ".wrl";
}

void RunVisualizationPreview(G4UImanager* uiManager, int runNumber) {
    auto* visManager = new G4VisExecutive("quiet");
    visManager->Initialize();

    uiManager->ApplyCommand("/vis/open VRML2FILE");
    uiManager->ApplyCommand("/vis/verbose errors");
    uiManager->ApplyCommand("/vis/viewer/set/autoRefresh false");
    uiManager->ApplyCommand("/vis/drawVolume");
    uiManager->ApplyCommand("/vis/geometry/set/visibility World 0 true");
    uiManager->ApplyCommand("/vis/geometry/set/colour World 0.2 0.2 0.2 0.05");
    uiManager->ApplyCommand("/vis/viewer/set/viewpointThetaPhi 55.94 61.62 deg");
    uiManager->ApplyCommand("/vis/viewer/zoom 0.45");
    uiManager->ApplyCommand("/vis/viewer/set/upVector -0.92 0.3 0.25");
    uiManager->ApplyCommand("/vis/geometry/set/colour BeTarget 0.4 0.95 0.2 0.6");
    uiManager->ApplyCommand("/tracking/storeTrajectory 2");
    uiManager->ApplyCommand("/vis/filtering/trajectories/create/attributeFilter neutronFilter ParticleName");
    uiManager->ApplyCommand("/vis/filtering/trajectories/addValue neutronFilter neutron");
    uiManager->ApplyCommand("/vis/scene/add/trajectories smooth neutronFilter");
    uiManager->ApplyCommand("/vis/scene/endOfEventAction accumulate -1");
    uiManager->ApplyCommand("/vis/multithreading/maxEventQueueSize -1");

    uiManager->ApplyCommand("/run/beamOn " + std::to_string(kPreviewEventCount));

    uiManager->ApplyCommand("/vis/viewer/flush");
    uiManager->ApplyCommand("/tracking/storeTrajectory 0");
    uiManager->ApplyCommand("/vis/viewer/set/autoRefresh true");
    uiManager->ApplyCommand("/vis/filtering/trajectories/deleteFilter neutronFilter");
    uiManager->ApplyCommand("/vis/disable");

    delete visManager;

    OverrideVrmlCamera(GetVrmlPreviewPath(runNumber));
}

} // namespace

void PrintUsage(const char* programName) {
    std::cerr << "Usage: " << programName << " <run_number> <beam_energy_MeV> [target_thickness_mm] [--no-vis]" << std::endl;
    std::cerr << "  run_number           - Run identifier for output files" << std::endl;
    std::cerr << "  beam_energy_MeV      - Monoenergetic deuteron beam energy in MeV" << std::endl;
    std::cerr << "  target_thickness_mm  - Be target thickness in mm (default: 1.0)" << std::endl;
    std::cerr << "  --no-vis             - Disable visualization preview" << std::endl;
}

int main(int argc, char** argv) {

    // Check for minimum command-line arguments
    if (argc < 3) {
        PrintUsage(argv[0]);
        return 1;
    }

    int runNumber = std::atoi(argv[1]);
    monoEnergyMeV = std::atof(argv[2]);
    
    // Optional: target thickness (default 1.0 mm)
    if (argc >= 4 && std::string(argv[3]) != "--no-vis") {
        targetThicknessMM = std::atof(argv[3]);
    }
    
    // Check for --no-vis flag
    enableVisualization = true;
    for (int i = 3; i < argc; i++) {
        if (std::string(argv[i]) == "--no-vis") {
            enableVisualization = false;
            break;
        }
    }
    
    if (monoEnergyMeV <= 0.0) {
        std::cerr << "Error: Beam energy must be positive" << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }
    
    if (targetThicknessMM <= 0.0) {
        std::cerr << "Error: Target thickness must be positive" << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }
    
    G4cout << "Run number: " << runNumber << G4endl;
    G4cout << "Beam energy: " << monoEnergyMeV << " MeV" << G4endl;
    G4cout << "Target thickness: " << targetThicknessMM << " mm" << G4endl;
    G4cout << "Visualization: " << (enableVisualization ? "enabled" : "disabled") << G4endl;
    G4cout << "Output directory: " << outputDirectory << G4endl;
    
    // Set the run number in RunAction for output filenames
    RunAction::runNumber = runNumber;
    
    G4Random::setTheSeed(static_cast<long>(std::time(nullptr)));

    ConfigureGeant4DataEnvironment();
    ConfigureVrmlEnvironment(runNumber);

    // Create multithreaded run manager
    G4MTRunManager* runManager = new G4MTRunManager();

    // Use all available cores (or override with G4FORCENUMBEROFTHREADS)
    const auto availableThreads = std::max(1, G4Threading::G4GetNumberOfCores());
    runManager->SetNumberOfThreads(availableThreads);

    runManager->SetVerboseLevel(0);
    runManager->SetUserInitialization(new DetectorConstruction());
    runManager->SetUserInitialization(new PhysicsList());
    runManager->SetUserInitialization(new ActionInitialization());

    G4UImanager* uiManager = G4UImanager::GetUIpointer();
    ConfigureVerbosity(uiManager);
    uiManager->ApplyCommand("/run/initialize");

    // Capture the first 1000 events into a VRML file for quick visualization (if enabled)
    if (enableVisualization) {
        RunVisualizationPreview(uiManager, runNumber);
    }

    // Start the beam-on simulation
    const G4String runString = "/run/beamOn " + std::to_string(numParticles);
    uiManager->ApplyCommand(runString);

    delete runManager;

    return 0;
}
