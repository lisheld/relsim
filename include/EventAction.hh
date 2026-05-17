#ifndef B5EventAction_h
#define B5EventAction_h 1

#include "G4UserEventAction.hh"
#include "globals.hh"

class G4Event;

namespace B5
{

class EventAction : public G4UserEventAction
{
  public:
    EventAction() = default;
    ~EventAction() override = default;

    void BeginOfEventAction(const G4Event*) override {}
    void EndOfEventAction(const G4Event*) override {}
};

}  // namespace B5

#endif
