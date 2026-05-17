#include "DetectorConstruction.hh"
#include "MagneticField.hh"
#include "Constants.hh"

#include "G4Box.hh"
#include "G4ChordFinder.hh"
#include "G4ClassicalRK4.hh"
#include "G4Colour.hh"
#include "G4EqMagElectricField.hh"
#include "G4FieldManager.hh"
#include "G4LogicalVolume.hh"
#include "G4MagIntegratorDriver.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4TransportationManager.hh"
#include "G4UserLimits.hh"
#include "G4VisAttributes.hh"

namespace B5
{

G4ThreadLocal MagneticField* DetectorConstruction::fMagneticField = nullptr;
G4ThreadLocal G4FieldManager* DetectorConstruction::fFieldMgr     = nullptr;

DetectorConstruction::DetectorConstruction()  {}
DetectorConstruction::~DetectorConstruction() {}

void DetectorConstruction::ConstructMaterials()
{
  auto nist = G4NistManager::Instance();
  nist->FindOrBuildMaterial("G4_Galactic");
  nist->FindOrBuildMaterial("G4_Al");
  nist->FindOrBuildMaterial("G4_Si");
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  ConstructMaterials();
  auto vacuum   = G4Material::GetMaterial("G4_Galactic");
  auto aluminum = G4Material::GetMaterial("G4_Al");
  auto silicon  = G4Material::GetMaterial("G4_Si");

  // ================================================================
  // World — thin slab in z acts as the vacuum chamber disk.
  // Particles exiting in z or x/y are killed automatically.
  // ================================================================
  G4double worldHalfX = 43.0 * cm;   // contains orbits up to ~40cm radius
  G4double worldHalfY = 43.0 * cm;  // source at y=0, VS at y=40.6cm
  G4double worldHalfZ = 2.5 * cm;   // thin vacuum chamber
  auto worldSolid   = new G4Box("worldBox", worldHalfX, worldHalfY, worldHalfZ);
  auto worldLogical = new G4LogicalVolume(worldSolid, vacuum, "worldLogical");
  auto worldPhysical = new G4PVPlacement(nullptr, {}, worldLogical,
                                          "worldPhysical", nullptr, false, 0, true);

  auto userLimits = new G4UserLimits();
  userLimits->SetMaxAllowedStep(5.0 * cm);
  userLimits->SetUserMaxTrackLength(50.0 * m);  // kill trapped orbits
  worldLogical->SetUserLimits(userLimits);

  auto worldVis = new G4VisAttributes(G4Colour(1., 1., 1., 0.3));
  worldVis->SetForceWireframe(true);
  worldLogical->SetVisAttributes(worldVis);

  // ================================================================
  // Geometry parameters
  // ================================================================
  const G4double rho       = kRho;          // 20.3 cm
  const G4double d         = kPlateSep;     // 0.180 cm
  const G4double vsLen     = kPlateLen;     // 10 cm
  const G4double slitW     = kSlitWidth;    // 2 mm
  const G4double wallThick = 5.0 * mm;      // back wall thickness
  const G4double slitThick = 1.0 * cm;      // slit wall thickness in y
  const G4double wallExt   = 15.0 * cm;     // slit baffle extent in x
  const G4double plateT    = 1.0 * mm;      // VS plate thickness (y)

  // z-extents from measurements
  // Slit height limited by chamber thickness
  const G4double slitH  = std::min(kSlitHeight, 2.0 * worldHalfZ - 1.0 * mm);
  const G4double plateH = 2.0 * worldHalfZ - 1.0 * mm;  // VS plates fit inside chamber

  // Kill any particle entering a solid volume (no scattering, no secondaries)
  auto killLimits = new G4UserLimits();
  killLimits->SetUserMaxTrackLength(0.0);

  // Vis attributes
  auto alVis = new G4VisAttributes(G4Colour(0.7, 0.7, 0.7, 0.5));
  alVis->SetForceSolid(true);
  auto plateVis = new G4VisAttributes(G4Colour(0.85, 0.65, 0.13, 0.9));
  plateVis->SetForceSolid(true);
  auto pinVis = new G4VisAttributes(G4Colour(0.2, 0.8, 0.2, 0.9));
  pinVis->SetForceSolid(true);
  auto wallVis = new G4VisAttributes(G4Colour(0.5, 0.5, 0.6, 0.4));
  wallVis->SetForceSolid(true);

  // ================================================================
  // Back wall in y-z plane at x ~ 0 — limits orbits to half-circle
  //   Two openings: at y=0 for the source, at y=2*rho for VS entrance
  // ================================================================
  // Back wall on the -x side of x=0 — blocks particles going to negative x.
  // No source opening (source is at x=1mm, past the wall).
  // Only opening: VS entrance at y=2*rho (±d/2).
  G4double bwCenterX  = -wallThick / 2.0;
  G4double bwHalfZ    = worldHalfZ;

  // Bottom segment: y from world edge to (2*rho - d/2)
  G4double bw1Ymin = -worldHalfY + 1.0 * mm;
  G4double bw1Ymax = 2.0 * rho - d / 2.0;
  auto bw1S = new G4Box("backWall1", wallThick/2, (bw1Ymax-bw1Ymin)/2, bwHalfZ);
  auto bw1L = new G4LogicalVolume(bw1S, aluminum, "backWall1Log");
  new G4PVPlacement(nullptr, G4ThreeVector(bwCenterX, (bw1Ymin+bw1Ymax)/2, 0),
                    bw1L, "backWall1Phys", worldLogical, false, 0, true);
  bw1L->SetVisAttributes(wallVis);
  bw1L->SetUserLimits(killLimits);

  // Top segment: y from (2*rho + d/2) to world edge
  G4double bw2Ymin = 2.0 * rho + d / 2.0;
  G4double bw2Ymax = worldHalfY - 1.0 * mm;
  auto bw2S = new G4Box("backWall2", wallThick/2, (bw2Ymax-bw2Ymin)/2, bwHalfZ);
  auto bw2L = new G4LogicalVolume(bw2S, aluminum, "backWall2Log");
  new G4PVPlacement(nullptr, G4ThreeVector(bwCenterX, (bw2Ymin+bw2Ymax)/2, 0),
                    bw2L, "backWall2Phys", worldLogical, false, 0, true);
  bw2L->SetVisAttributes(wallVis);
  bw2L->SetUserLimits(killLimits);

  // ================================================================
  // Momentum-selecting slit at 90° position
  //   Full wall at y = rho spanning entire world x and z.
  //   Rectangular opening: slitW (8mm) wide × slitH (28mm) tall at x = rho.
  //   Five aluminum blocks form the wall around the opening.
  // ================================================================
  G4double slitLeft  = rho - slitW / 2.0;
  G4double slitRight = rho + slitW / 2.0;
  G4double slitXmin  = 0.1 * mm;  // start just past x=0 (back wall is on -x side)
  G4double slitXmax  = worldHalfX - 1.0 * mm;   // extend to world edge
  G4double fullZ     = worldHalfZ - 0.5 * mm;   // nearly full world z

  // Left block: x from slitXmin to slitLeft, full z
  G4double lHalfX   = (slitLeft - slitXmin) / 2.0;
  G4double lCenterX = (slitXmin + slitLeft) / 2.0;
  auto leftWallS = new G4Box("slitLeftWall", lHalfX, slitThick/2, fullZ);
  auto leftWallL = new G4LogicalVolume(leftWallS, aluminum, "slitLeftWallLog");
  new G4PVPlacement(nullptr, G4ThreeVector(lCenterX, rho, 0),
                    leftWallL, "slitLeftWallPhys", worldLogical, false, 0, true);
  leftWallL->SetVisAttributes(alVis);
  leftWallL->SetUserLimits(killLimits);

  // Right block: x from slitRight to slitXmax, full z
  G4double rHalfX   = (slitXmax - slitRight) / 2.0;
  G4double rCenterX = (slitRight + slitXmax) / 2.0;
  auto rightWallS = new G4Box("slitRightWall", rHalfX, slitThick/2, fullZ);
  auto rightWallL = new G4LogicalVolume(rightWallS, aluminum, "slitRightWallLog");
  new G4PVPlacement(nullptr, G4ThreeVector(rCenterX, rho, 0),
                    rightWallL, "slitRightWallPhys", worldLogical, false, 0, true);
  rightWallL->SetVisAttributes(alVis);
  rightWallL->SetUserLimits(killLimits);

  // Top/bottom blocks: only if slit opening is smaller than the world z
  G4double topSlitHalfZ = (fullZ - slitH / 2.0) / 2.0;
  if (topSlitHalfZ > 0.1 * mm) {
    G4double topSlitCZ = (slitH / 2.0 + fullZ) / 2.0;
    auto topSlitS = new G4Box("slitTopWall", slitW/2, slitThick/2, topSlitHalfZ);
    auto topSlitL = new G4LogicalVolume(topSlitS, aluminum, "slitTopWallLog");
    new G4PVPlacement(nullptr, G4ThreeVector(rho, rho, +topSlitCZ),
                      topSlitL, "slitTopWallPhys", worldLogical, false, 0, true);
    topSlitL->SetVisAttributes(alVis);
    topSlitL->SetUserLimits(killLimits);

    auto botSlitS = new G4Box("slitBotWall", slitW/2, slitThick/2, topSlitHalfZ);
    auto botSlitL = new G4LogicalVolume(botSlitS, aluminum, "slitBotWallLog");
    new G4PVPlacement(nullptr, G4ThreeVector(rho, rho, -topSlitCZ),
                      botSlitL, "slitBotWallPhys", worldLogical, false, 0, true);
    botSlitL->SetVisAttributes(alVis);
    botSlitL->SetUserLimits(killLimits);
  }

  // ================================================================
  // Slit scoring volume — thin vacuum plane just past the slit (+y side)
  //   Records momentum of particles that pass through the slit.
  // ================================================================
  G4double detThick = 0.1 * mm;
  auto slitDetS = new G4Box("slitDetector", slitW/2, detThick/2, slitH/2);
  auto slitDetL = new G4LogicalVolume(slitDetS, vacuum, "slitDetectorLog");
  new G4PVPlacement(nullptr,
    G4ThreeVector(rho, rho + slitThick/2 + detThick/2, 0),
    slitDetL, "slitDetectorPhys", worldLogical, false, 0, true);
  slitDetL->SetVisAttributes(G4VisAttributes::GetInvisible());

  // ================================================================
  // Velocity selector plates at 180° position
  //   Entrance at (0, 2*rho), plates extend in -x for vsLen.
  //   Plates separated by d in y, centered at y = 2*rho.
  // ================================================================
  G4double vsCX = -vsLen / 2.0;
  G4double vsCY = 2.0 * rho;

  auto topPlateS = new G4Box("vsTopPlate", vsLen/2, plateT/2, plateH/2);
  auto topPlateL = new G4LogicalVolume(topPlateS, aluminum, "vsTopPlateLog");
  new G4PVPlacement(nullptr,
    G4ThreeVector(vsCX, vsCY + d/2 + plateT/2, 0),
    topPlateL, "vsTopPlatePhys", worldLogical, false, 0, true);
  topPlateL->SetVisAttributes(plateVis);
  topPlateL->SetUserLimits(killLimits);

  auto botPlateS = new G4Box("vsBotPlate", vsLen/2, plateT/2, plateH/2);
  auto botPlateL = new G4LogicalVolume(botPlateS, aluminum, "vsBotPlateLog");
  new G4PVPlacement(nullptr,
    G4ThreeVector(vsCX, vsCY - d/2 - plateT/2, 0),
    botPlateL, "vsBotPlatePhys", worldLogical, false, 0, true);
  botPlateL->SetVisAttributes(plateVis);
  botPlateL->SetUserLimits(killLimits);

  // ================================================================
  // VS exit scoring volume — thin vacuum plane at VS exit
  // ================================================================
  G4double vsDetThick = 0.1 * mm;
  auto vsDetS = new G4Box("vsDetector", vsDetThick/2, d/2, plateH/2);
  auto vsDetL = new G4LogicalVolume(vsDetS, vacuum, "vsDetectorLog");
  new G4PVPlacement(nullptr,
    G4ThreeVector(-vsLen - vsDetThick/2, vsCY, 0),
    vsDetL, "vsDetectorPhys", worldLogical, false, 0, true);
  vsDetL->SetVisAttributes(G4VisAttributes::GetInvisible());

  // ================================================================
  // PIN diode detector — right after VS exit scoring volume
  // ================================================================
  G4double pinThick = 300.0 * um;

  // PIN diode spans full VS gap width (d) and full plate height
  auto pinS = new G4Box("pinDiode", pinThick/2, d/2, plateH/2);
  auto pinL = new G4LogicalVolume(pinS, silicon, "pinDiodeLog");
  new G4PVPlacement(nullptr,
    G4ThreeVector(-vsLen - vsDetThick - pinThick/2, vsCY, 0),
    pinL, "pinDiodePhys", worldLogical, false, 0, true);
  pinL->SetVisAttributes(pinVis);

  return worldPhysical;
}

void DetectorConstruction::ConstructSDandField()
{
  if (!fMagneticField) {
    fMagneticField = new MagneticField();
    auto globalFieldMgr = G4TransportationManager::GetTransportationManager()
                                                  ->GetFieldManager();
    globalFieldMgr->SetDetectorField(fMagneticField);

    auto equation = new G4EqMagElectricField(fMagneticField);
    G4int nvar = 8;
    auto stepper = new G4ClassicalRK4(equation, nvar);
    auto driver = new G4MagInt_Driver(0.01 * CLHEP::mm, stepper,
                                      stepper->GetNumberOfVariables());
    auto chordFinder = new G4ChordFinder(driver);
    globalFieldMgr->SetChordFinder(chordFinder);
  }
}

}  // namespace B5
