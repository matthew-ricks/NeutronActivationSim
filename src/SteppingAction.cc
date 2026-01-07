#include "SteppingAction.hh"
#include "RunAction.hh"

#include "G4Neutron.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4TrackStatus.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VProcess.hh"
#include "G4SystemOfUnits.hh"

#include <iomanip>

namespace {

bool TrackHasEnded(const G4Track* track, const G4StepPoint* postPoint) {
    const auto status = track->GetTrackStatus();
    if (status == fStopAndKill || status == fKillTrackAndSecondaries || status == fStopButAlive) {
        return true;
    }
    if (postPoint && postPoint->GetStepStatus() == fWorldBoundary) {
        return true;
    }
    return false;
}

const G4VPhysicalVolume* ResolveVolume(const G4StepPoint* pre, const G4StepPoint* post) {
    if (pre && pre->GetPhysicalVolume()) {
        return pre->GetPhysicalVolume();
    }
    if (post && post->GetPhysicalVolume()) {
        return post->GetPhysicalVolume();
    }
    return nullptr;
}

} // namespace

SteppingAction::SteppingAction(RunAction* runAction)
    : G4UserSteppingAction(), fRunAction(runAction) {
    buffer.setf(std::ios::fixed);
    buffer.precision(6);
}

SteppingAction::~SteppingAction() {}

void SteppingAction::UserSteppingAction(const G4Step* step) {
    const G4Track* track = step->GetTrack();
    if (!track || track->GetDefinition() != G4Neutron::Neutron()) {
        return;
    }

    const G4int trackId = track->GetTrackID();
    auto [it, inserted] = activeTracks.try_emplace(trackId);
    auto& history = it->second;
    if (inserted) {
        history.trackId = trackId;
        history.parentId = track->GetParentID();
        const G4VProcess* creator = track->GetCreatorProcess();
        history.creationProcess = creator ? creator->GetProcessName() : "primary";
        history.creationEnergy = track->GetVertexKineticEnergy();

        const auto* pre = step->GetPreStepPoint();
        if (pre) {
            history.points.push_back(pre->GetPosition());
        } else {
            history.points.push_back(track->GetPosition());
        }
    }

    const auto* pre = step->GetPreStepPoint();
    const auto* post = step->GetPostStepPoint();
    const G4ThreeVector position = post ? post->GetPosition() : (pre ? pre->GetPosition() : track->GetPosition());
    history.points.push_back(position);

    const auto* volume = ResolveVolume(pre, post);
    const G4String volumeName = volume ? volume->GetName() : "World";
    const G4ThreeVector& direction = track->GetMomentumDirection();
    const G4double kineticEnergy = post ? post->GetKineticEnergy() : (pre ? pre->GetKineticEnergy() : track->GetKineticEnergy());

    buffer << trackId << ","
           << track->GetCurrentStepNumber() << ","
           << position.x() / CLHEP::mm << ","
           << position.y() / CLHEP::mm << ","
           << position.z() / CLHEP::mm << ","
           << kineticEnergy / CLHEP::MeV << ","
           << direction.x() << ","
           << direction.y() << ","
           << direction.z() << ","
           << volumeName << "\n";

    if (TrackHasEnded(track, post)) {
        completedTracks.push_back(std::move(history));
        activeTracks.erase(it);
    }
}

std::string SteppingAction::GetBufferedOutput() const {
    return buffer.str();
}

std::string SteppingAction::GetPrimaryBufferOutput() const {
    return uniquePrimaryBuffer.str();
}

std::vector<SteppingAction::NeutronTrackHistory> SteppingAction::ConsumeNeutronTracks() {
    std::vector<NeutronTrackHistory> allTracks;
    allTracks.reserve(activeTracks.size() + completedTracks.size());

    for (auto& entry : activeTracks) {
        allTracks.push_back(std::move(entry.second));
    }
    activeTracks.clear();

    for (auto& track : completedTracks) {
        allTracks.push_back(std::move(track));
    }
    completedTracks.clear();

    return allTracks;
}
