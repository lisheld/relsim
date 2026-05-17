#ifndef B5SteppingAction_h
#define B5SteppingAction_h 1

#include "G4UserSteppingAction.hh"

class G4Step;

namespace B5
{

class SteppingAction : public G4UserSteppingAction
{
  public:
    SteppingAction() = default;
    ~SteppingAction() override = default;

    void UserSteppingAction(const G4Step*) override;
};

}  // namespace B5

#endif
