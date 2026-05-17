#include "MagneticField.hh"
#include "Constants.hh"

#include "G4GenericMessenger.hh"

#include <cmath>
#include <fstream>
#include <sstream>
#include <map>
#include <algorithm>

namespace B5
{

G4double MagneticField::Interpolate(
    const std::vector<std::pair<double,double>>& table, double x)
{
  if (table.empty()) return 1.0;
  if (x <= table.front().first) return table.front().second;
  if (x >= table.back().first)  return table.back().second;
  for (size_t i = 0; i + 1 < table.size(); ++i) {
    if (x >= table[i].first && x <= table[i+1].first) {
      double t = (x - table[i].first) / (table[i+1].first - table[i].first);
      return table[i].second + t * (table[i+1].second - table[i].second);
    }
  }
  return 1.0;
}

G4double MagneticField::CorrectionAt(double R_cm, double phi_deg, double absZ_cm) const
{
  return Interpolate(fCorrR, R_cm)
       * Interpolate(fCorrPhi, phi_deg)
       * Interpolate(fCorrZ, absZ_cm);
}

// Parse a two-column CSV (header + data), average duplicates, normalize by 100.
// Returns sorted (coordinate, B/100) pairs.
static std::vector<std::pair<double,double>> LoadCSV(
    const G4String& path, const G4String& name)
{
  std::ifstream file(path);
  if (!file.is_open()) {
    G4ExceptionDescription msg;
    msg << "Cannot open " << path;
    G4Exception("MagneticField::LoadCorrections", "Field001",
                FatalException, msg);
  }

  // Skip header
  std::string line;
  std::getline(file, line);

  // Read data, accumulate for averaging
  std::map<double, std::pair<double,int>> accum;  // coord -> (sum, count)
  while (std::getline(file, line)) {
    if (line.empty()) continue;
    std::istringstream ss(line);
    double coord, B;
    char comma;
    ss >> coord >> comma >> B;
    accum[coord].first += B;
    accum[coord].second += 1;
  }

  // Build sorted table of (coord, B/100)
  std::vector<std::pair<double,double>> table;
  for (auto& [coord, sumcount] : accum) {
    double avg = sumcount.first / sumcount.second;
    table.push_back({coord, avg / 100.0});
  }

  G4cout << "  Loaded " << name << ": " << table.size()
         << " points from " << path << G4endl;
  return table;
}

MagneticField::MagneticField()
{
  DefineCommands();
}

MagneticField::~MagneticField()
{
  delete fMessenger;
}

void MagneticField::LoadCorrections(const G4String& folder)
{
  G4cout << "Loading field corrections from: " << folder << G4endl;
  fCorrR   = LoadCSV(folder + "/varying_R.csv",   "R(cm)");
  fCorrPhi = LoadCSV(folder + "/varying_phi.csv", "phi(deg)");
  fCorrZ   = LoadCSV(folder + "/varying_z.csv",   "z(cm)");
  fUniform = false;

  double corrAtSlit = CorrectionAt(kRho / CLHEP::cm, 0.0, 0.0);
  G4cout << "  Correction at slit (R=" << kRho/CLHEP::cm
         << "cm, phi=0, z=0): " << corrAtSlit << G4endl;
}

void MagneticField::SetFieldAtSlit(G4double val)
{
  if (fUniform || fCorrR.empty()) {
    fBz = val;
  } else {
    double corrAtSlit = CorrectionAt(kRho / CLHEP::cm, 0.0, 0.0);
    fBz = val / corrAtSlit;
    G4cout << "Field at slit = " << val / CLHEP::gauss << " G"
           << " -> nominal Bz = " << fBz / CLHEP::gauss << " G"
           << " (correction = " << corrAtSlit << ")" << G4endl;
  }
}

void MagneticField::GetFieldValue(const G4double point[4], double* field) const
{
  field[0] = 0.;
  field[1] = 0.;

  if (fUniform || fCorrR.empty()) {
    field[2] = fBz;
  } else {
    G4double dx = point[0];
    G4double dy = point[1] - kRho;
    G4double dz = point[2];

    G4double R_cm    = std::sqrt(dx*dx + dy*dy) / CLHEP::cm;
    G4double phi_deg = std::atan2(dy, dx) * 180.0 / CLHEP::pi;
    G4double absZ_cm = std::abs(dz) / CLHEP::cm;

    field[2] = fBz * CorrectionAt(R_cm, phi_deg, absZ_cm);
  }

  // E field: non-zero only inside velocity selector gap
  field[3] = 0.;
  field[4] = 0.;
  field[5] = 0.;

  if (fVoltage != 0.) {
    G4double x = point[0];
    G4double y = point[1];
    if (x > kVSxMin && x < kVSxMax &&
        y > (kVSyCenter - kVSyHalf) && y < (kVSyCenter + kVSyHalf)) {
      field[4] = -fVoltage / kPlateSep;
    }
  }
}

void MagneticField::DefineCommands()
{
  fMessenger = new G4GenericMessenger(this, "/B5/field/", "Field control");

  auto& valueCmd = fMessenger->DeclareMethodWithUnit("value", "tesla",
    &MagneticField::SetField, "Set nominal magnetic field strength.");
  valueCmd.SetParameterName("field", true);
  valueCmd.SetDefaultValue("0.01013");

  auto& slitCmd = fMessenger->DeclareMethodWithUnit("slitValue", "gauss",
    &MagneticField::SetFieldAtSlit,
    "Set field at slit location (adjusts nominal for non-uniformity).");
  slitCmd.SetParameterName("field", true);
  slitCmd.SetDefaultValue("101.3");

  auto& voltCmd = fMessenger->DeclareMethodWithUnit("voltage", "volt",
    &MagneticField::SetVoltage, "Set velocity selector voltage.");
  voltCmd.SetParameterName("voltage", true);
  voltCmd.SetDefaultValue("0");

  fMessenger->DeclareMethod("corrections", &MagneticField::LoadCorrections,
    "Load field corrections from folder (containing varying_R/phi/z.csv).");

  fMessenger->DeclareProperty("uniform", fUniform,
    "Use perfectly uniform field (no corrections).");
}

}  // namespace B5
