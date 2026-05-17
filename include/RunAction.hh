#ifndef B5RunAction_h
#define B5RunAction_h 1

#include "G4UserRunAction.hh"

class G4Run;

namespace B5
{

class RunAction : public G4UserRunAction
{
  public:
    RunAction();
    ~RunAction() override = default;

    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;
};

}  // namespace B5

#endif
