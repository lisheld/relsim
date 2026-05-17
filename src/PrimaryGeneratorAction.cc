#include "PrimaryGeneratorAction.hh"

#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "Randomize.hh"

#include <cmath>

namespace B5
{

// Sample kinetic energy from allowed beta spectrum: N(K) ~ p * E * (Q-K)^2
// using rejection sampling.  K = kinetic energy, E = K + mc2, p = sqrt(E^2 - mc2^2).
static G4double SampleBetaEnergy(G4double Q, G4double mc2)
{
  // Find maximum of f(K) = p * E * (Q-K)^2 for rejection sampling.
  // The peak is near K ~ Q/3 for allowed transitions.
  // We'll use a simple upper bound by evaluating at several points.
  G4double fmax = 0.0;
  for (int i = 1; i < 100; ++i) {
    G4double K = Q * i / 100.0;
    G4double E = K + mc2;
    G4double p = std::sqrt(E * E - mc2 * mc2);
    G4double f = p * E * (Q - K) * (Q - K);
    if (f > fmax) fmax = f;
  }
  fmax *= 1.01;  // small safety margin

  // Rejection sampling
  while (true) {
    G4double K = Q * G4UniformRand();
    G4double E = K + mc2;
    G4double p = std::sqrt(E * E - mc2 * mc2);
    G4double f = p * E * (Q - K) * (Q - K);
    if (G4UniformRand() * fmax <= f) return K;
  }
}

// Isotropic random direction (uniform on 4π sphere)
static G4ThreeVector RandomDirectionIsotropic()
{
  G4double cosTheta = 2.0 * G4UniformRand() - 1.0;
  G4double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);
  G4double phi = 2.0 * CLHEP::pi * G4UniformRand();
  return G4ThreeVector(sinTheta * std::cos(phi), sinTheta * std::sin(phi), cosTheta);
}

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
  fParticleGun = new G4ParticleGun(1);

  auto electron = G4ParticleTable::GetParticleTable()->FindParticle("e-");
  fParticleGun->SetParticleDefinition(electron);
  fParticleGun->SetParticlePosition(G4ThreeVector(1.0 * mm, 0., 0.));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
  // Sr-90/Y-90 beta source (secular equilibrium: equal probability)
  //   Sr-90 -> Y-90 + e- + anti_nu_e  (endpoint 0.546 MeV)
  //   Y-90  -> Zr-90 + e- + anti_nu_e (endpoint 2.27  MeV)
  constexpr G4double Q_Sr90 = 0.546 * CLHEP::MeV;
  constexpr G4double Q_Y90  = 2.27  * CLHEP::MeV;
  constexpr G4double mc2    = 0.511 * CLHEP::MeV;

  G4double Q = (G4UniformRand() < 0.5) ? Q_Sr90 : Q_Y90;
  G4double Ekin = SampleBetaEnergy(Q, mc2);

  // ±45° cone about +x axis
  G4double halfAngle = 45.0 * CLHEP::deg;
  G4double cosMin = std::cos(halfAngle);
  G4double cosTheta = cosMin + (1.0 - cosMin) * G4UniformRand();
  G4double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);
  G4double phi = 2.0 * CLHEP::pi * G4UniformRand();
  G4ThreeVector dir(cosTheta, sinTheta * std::cos(phi), sinTheta * std::sin(phi));

  fParticleGun->SetParticleEnergy(Ekin);
  fParticleGun->SetParticleMomentumDirection(dir);
  fParticleGun->GeneratePrimaryVertex(event);
}

}  // namespace B5
