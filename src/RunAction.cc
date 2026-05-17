#include "RunAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"

namespace B5
{

RunAction::RunAction()
{
  auto am = G4AnalysisManager::Instance();
  am->SetVerboseLevel(1);
  am->SetDefaultFileType("csv");

  // -- At the momentum slit --
  am->CreateH1("pSlit",    "Momentum at slit;p [MeV/c];counts",       300, 0.0, 3.0);   // 0
  am->CreateH1("betaSlit", "Velocity at slit;#beta = v/c;counts",     200, 0.0, 1.0);    // 1

  // -- At the VS exit (through the selector) --
  am->CreateH1("pVS",      "Momentum at VS exit;p [MeV/c];counts",    300, 0.0, 3.0);    // 2
  am->CreateH1("betaVS",   "Velocity at VS exit;#beta = v/c;counts",  200, 0.0, 1.0);    // 3

  // -- At the PIN diode --
  am->CreateH1("betaPIN",  "Velocity at PIN diode;#beta = v/c;counts",200, 0.0, 1.0);    // 4
  am->CreateH1("ekinPIN",  "Kinetic energy at PIN;K [MeV];counts",    300, 0.0, 3.0);    // 5
}

void RunAction::BeginOfRunAction(const G4Run*)
{
  auto am = G4AnalysisManager::Instance();
  am->OpenFile("relsim");
}

void RunAction::EndOfRunAction(const G4Run*)
{
  auto am = G4AnalysisManager::Instance();
  am->Write();
  am->CloseFile();
}

}  // namespace B5
