#include "RunAction.hh"
#include "SteppingAction.hh"
#include "PrimaryGeneratorAction.hh"
#include "MyGlobals.hh"
#include "G4Run.hh"
#include "G4Threading.hh"
#include "G4SystemOfUnits.hh"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

std::vector<std::string> RunAction::bufferList;
std::mutex RunAction::bufferMutex;
std::vector<SteppingAction::NeutronTrackHistory> RunAction::globalNeutronTracks;
std::mutex RunAction::trackMutex;
G4int RunAction::runNumber = 0;

namespace {

    void WriteTrackShapes(std::ofstream& out, const std::vector<SteppingAction::NeutronTrackHistory>& tracks) {
        for (const auto& track : tracks) {
            if (track.points.size() < 2) {
                continue;
            }

            out << "Shape {\n"
                << "  appearance Appearance { material Material { diffuseColor "
                << "1 1 1 emissiveColor 1 1 1"
                << " } }\n"
                << "  geometry IndexedLineSet {\n"
                << "    coord Coordinate { point [\n";
            for (const auto& point : track.points) {
                out << "      " << point.x() / CLHEP::mm << " "
                    << point.y() / CLHEP::mm << " "
                    << point.z() / CLHEP::mm << ",\n";
            }
            out << "    ] }\n"
                << "    coordIndex [ ";
            for (size_t i = 0; i < track.points.size(); ++i) {
                out << i << " ";
            }
            out << "-1 ]\n"
                << "  }\n"
                << "}\n";
        }
    }

    std::string ResolvePreviewVrmlPath() {
        const char* dest = std::getenv("G4VRMLFILE_DEST_DIR");
        std::string directory = dest && dest[0] != '\0'
            ? dest
            : std::string("/home/mttricks/NeutronActivationSim/data/");
        if (!directory.empty() && directory.back() != '/' && directory.back() != '\\') {
            directory.push_back('/');
        }

        const char* file = std::getenv("G4VRMLFILE_FILE_NAME");
        std::string filename = file && file[0] != '\0'
            ? file
            : "preview_run_" + std::to_string(RunAction::runNumber) + ".wrl";

        return directory + filename;
    }

    void AppendTracksToPreviewFile(const std::vector<SteppingAction::NeutronTrackHistory>& tracks) {
        if (tracks.empty()) {
            return;
        }

        const std::string previewPath = ResolvePreviewVrmlPath();
        std::ifstream exists(previewPath);
        if (!exists) {
            G4cerr << "Preview VRML file not found: " << previewPath << G4endl;
            return;
        }
        exists.close();

        std::ofstream vrml(previewPath, std::ios::app);
        if (!vrml) {
            G4cerr << "Failed to append neutron tracks to: " << previewPath << G4endl;
            return;
        }

        vrml << "\n#----- NEUTRON TRACKS (white)\n";
        WriteTrackShapes(vrml, tracks);
        vrml.close();
        G4cout << "Appended " << tracks.size() << " neutron tracks to " << previewPath << G4endl;
    }
}

RunAction::RunAction()
    : steppingAction(nullptr), primaryGeneratorAction(nullptr),
      fNumBins(1000), fMinEnergy(0.*MeV), fMaxEnergy(10.*MeV) {}

RunAction::~RunAction() {}

void RunAction::BeginOfRunAction(const G4Run*) {
    if (G4Threading::IsMasterThread()) {
        bufferList.clear();
        globalNeutronTracks.clear();
    }
}

void RunAction::EndOfRunAction(const G4Run*) {
    if (!G4Threading::IsMasterThread()) {
        if (steppingAction) {
            std::lock_guard<std::mutex> lock(bufferMutex);
            bufferList.push_back(steppingAction->GetBufferedOutput());
        }

        if (steppingAction) {
            auto threadTracks = steppingAction->ConsumeNeutronTracks();
            if (!threadTracks.empty()) {
                std::lock_guard<std::mutex> lock(trackMutex);
                for (auto& track : threadTracks) {
                    globalNeutronTracks.push_back(std::move(track));
                }
            }
        }
    }

    if (G4Threading::IsMasterThread()) {
        // Filename includes thickness: neutron_production_thickness_<XXX>um_run_<N>.csv
        std::ostringstream thicknessStr;
        thicknessStr << std::fixed << std::setprecision(0) << (targetThicknessMM * 1000.0);
        std::string baseName = "thickness_" + thicknessStr.str() + "um_run_" + std::to_string(runNumber);
        
        std::ofstream neutronOut(outputDirectory + "/neutron_production_" + baseName + ".csv");
        neutronOut << "track_id,step_index,x(mm),y(mm),z(mm),energy(MeV),dir_x,dir_y,dir_z,volume\n";
        for (const auto& buf : bufferList)
            neutronOut << buf;
        neutronOut.close();

        std::vector<SteppingAction::NeutronTrackHistory> trackDump;
        {
            std::lock_guard<std::mutex> lock(trackMutex);
            trackDump = std::move(globalNeutronTracks);
            globalNeutronTracks.clear();
        }

        AppendTracksToPreviewFile(trackDump);
        
        G4cout << "Output files saved with base name: " << baseName << G4endl;
    }
}

void RunAction::SetSteppingAction(SteppingAction* stepper) {
    steppingAction = stepper;
}

void RunAction::SetPrimaryGeneratorAction(PrimaryGeneratorAction* pga) {
    primaryGeneratorAction = pga;
}