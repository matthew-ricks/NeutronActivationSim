#pragma once

#include "G4UserSteppingAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"
#include <sstream>
#include <unordered_map>
#include <vector>

class RunAction;

class SteppingAction : public G4UserSteppingAction {
public:
    struct NeutronTrackHistory {
        G4int trackId{0};
        G4int parentId{0};
        G4String creationProcess{"primary"};
        G4double creationEnergy{0.0};
        std::vector<G4ThreeVector> points;
    };

    SteppingAction(RunAction* runAction);
    ~SteppingAction();

    virtual void UserSteppingAction(const G4Step* step);

    std::string GetBufferedOutput() const;
    std::string GetPrimaryBufferOutput() const;
    std::vector<NeutronTrackHistory> ConsumeNeutronTracks();

private:
    RunAction* fRunAction;
    std::ostringstream buffer;              // neutron info
    std::ostringstream uniquePrimaryBuffer; // unique primaries per event
    std::unordered_map<G4int, NeutronTrackHistory> activeTracks;
    std::vector<NeutronTrackHistory> completedTracks;
};