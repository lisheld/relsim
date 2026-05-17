#include "SteppingAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VPhysicalVolume.hh"
#include "G4SystemOfUnits.hh"

namespace B5
{

void SteppingAction::UserSteppingAction(const G4Step* step)
{
  auto prePoint = step->GetPreStepPoint();
  auto preVol = prePoint->GetTouchableHandle()->GetVolume();
  if (!preVol) return;
  if (prePoint->GetStepStatus() != fGeomBoundary) return;

  auto am = G4AnalysisManager::Instance();
  const auto& name = preVol->GetName();

  G4double pMag = prePoint->GetMomentum().mag();
  G4double Etot = prePoint->GetTotalEnergy();
  G4double beta = pMag / Etot;

  if (name == "slitDetectorPhys") {
    am->FillH1(0, pMag / CLHEP::MeV);
    am->FillH1(1, beta);
  }
  else if (name == "vsDetectorPhys") {
    am->FillH1(2, pMag / CLHEP::MeV);
    am->FillH1(3, beta);
  }
  else if (name == "pinDiodePhys") {
    G4double mass = prePoint->GetMass();
    G4double Ekin = Etot - mass;
    am->FillH1(4, beta);
    am->FillH1(5, Ekin / CLHEP::MeV);
  }
}

}  // namespace B5
