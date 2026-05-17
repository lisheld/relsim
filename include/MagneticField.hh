#ifndef B5MagneticField_H
#define B5MagneticField_H 1

#include "G4ElectroMagneticField.hh"
#include "globals.hh"

#include <CLHEP/Units/SystemOfUnits.h>
#include <vector>
#include <utility>

class G4GenericMessenger;

namespace B5
{

class MagneticField : public G4ElectroMagneticField
{
  public:
    MagneticField();
    ~MagneticField() override;

    void GetFieldValue(const G4double point[4], double* field) const override;
    G4bool DoesFieldChangeEnergy() const override { return true; }

    void SetField(G4double val) { fBz = val; }
    G4double GetField() const { return fBz; }

    void SetVoltage(G4double val) { fVoltage = val; }
    void SetUniform(G4bool val) { fUniform = val; }

    // Load non-uniformity corrections from a folder containing
    // varying_R.csv, varying_phi.csv, varying_z.csv
    void LoadCorrections(const G4String& folder);

    // Set fBz so the field at the slit location (R=rho, phi=0, z=0) equals val
    void SetFieldAtSlit(G4double val);

  private:
    void DefineCommands();
    static G4double Interpolate(const std::vector<std::pair<double,double>>& table, double x);
    G4double CorrectionAt(double R_cm, double phi_deg, double absZ_cm) const;

    G4GenericMessenger* fMessenger = nullptr;
    G4double fBz = 101.3 * CLHEP::gauss;
    G4double fVoltage = 0.0;
    G4bool fUniform = false;

    std::vector<std::pair<double,double>> fCorrR;
    std::vector<std::pair<double,double>> fCorrPhi;
    std::vector<std::pair<double,double>> fCorrZ;
};

}  // namespace B5

#endif
