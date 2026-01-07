#ifndef RUNACTION_HH
#define RUNACTION_HH

#include "G4UserRunAction.hh"
#include "G4Run.hh"
#include "SteppingAction.hh"
#include <vector>
#include <string>
#include <mutex>
 
class PrimaryGeneratorAction;

class RunAction : public G4UserRunAction {
public:
    RunAction();
    ~RunAction() override;

    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;

    void SetSteppingAction(SteppingAction* stepper);
    void SetPrimaryGeneratorAction(PrimaryGeneratorAction* pga);

    static std::vector<std::string> bufferList;
    static std::mutex bufferMutex;
    static std::vector<SteppingAction::NeutronTrackHistory> globalNeutronTracks;
    static std::mutex trackMutex;
    static G4int runNumber;

private:
    SteppingAction* steppingAction;
    PrimaryGeneratorAction* primaryGeneratorAction;

    G4int fNumBins;
    G4double fMinEnergy;
    G4double fMaxEnergy;
};

#endif