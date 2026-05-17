#ifndef B5Constants_h
#define B5Constants_h 1

#include "globals.hh"
#include <CLHEP/Units/SystemOfUnits.h>

namespace B5
{

// Orbital radius of electrons in the spherical magnet (lab guide Fig. 1)
constexpr G4double kRho        = 20.3 * CLHEP::cm;
// Velocity selector plate separation
constexpr G4double kPlateSep   = 0.180 * CLHEP::cm;
// Velocity selector plate length
constexpr G4double kPlateLen   = 10.0 * CLHEP::cm;
// Momentum-selecting slit width
constexpr G4double kSlitWidth  = 8.0 * CLHEP::mm;
constexpr G4double kSlitHeight = 32.0 * CLHEP::mm;

// Derived: VS gap bounds (for E-field region check)
// VS entrance at (0, 2*kRho), extends in -x for kPlateLen
constexpr G4double kVSxMin     = -kPlateLen;
constexpr G4double kVSxMax     = 0.0;
constexpr G4double kVSyCenter  = 2.0 * kRho;
constexpr G4double kVSyHalf    = kPlateSep / 2.0;

}  // namespace B5

#endif
