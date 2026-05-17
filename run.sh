#!/bin/bash
# Build and run relsim with configurable parameters.
#
# Usage:
#   ./run.sh                                       # defaults
#   ./run.sh -B 101.3 -V 3800 -N 10000000         # custom params
#   ./run.sh -m uniform                            # uniform field
#   ./run.sh -m non-uniform                        # load from non-uniform/
#   ./run.sh -m my_data                            # load from my_data/
#
# Options:
#   -B <gauss>    B field at the momentum slit (default: 101.3)
#   -V <volts>    Velocity selector voltage (default: 3800)
#   -N <events>   Number of events (default: 10000000)
#   -m <mode>     "uniform" for uniform field, or folder name containing
#                 varying_R.csv, varying_phi.csv, varying_z.csv
#                 (default: non-uniform)

set -e

B="101.3"
V="3800"
N="10000000"
MODE="non-uniform"

while [[ $# -gt 0 ]]; do
  case "$1" in
    -B) B="$2"; shift 2 ;;
    -V) V="$2"; shift 2 ;;
    -N) N="$2"; shift 2 ;;
    -m) MODE="$2"; shift 2 ;;
    *)  echo "Unknown option: $1"; exit 1 ;;
  esac
done

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

# Validate mode
if [[ "$MODE" != "uniform" ]]; then
  CORR_DIR="$SCRIPT_DIR/$MODE"
  if [[ ! -d "$CORR_DIR" ]]; then
    echo "Error: correction folder '$CORR_DIR' does not exist."
    echo "Use -m uniform for a uniform field, or provide a folder with varying_R/phi/z.csv"
    exit 1
  fi
  for f in varying_R.csv varying_phi.csv varying_z.csv; do
    if [[ ! -f "$CORR_DIR/$f" ]]; then
      echo "Error: missing $f in $CORR_DIR"
      exit 1
    fi
  done
fi

# Build
echo "=== Building ==="
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
if [[ ! -f CMakeCache.txt ]]; then
  cmake -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qtbase;/opt/homebrew/opt/expat" "$SCRIPT_DIR"
fi
make -j$(sysctl -n hw.ncpu 2>/dev/null || nproc)

# Generate macro
TMPMAC=$(mktemp /tmp/relsim_XXXXXX.mac)

cat > "$TMPMAC" << EOF
/run/initialize
EOF

if [[ "$MODE" == "uniform" ]]; then
  cat >> "$TMPMAC" << EOF
/B5/field/uniform true
/B5/field/slitValue $B gauss
EOF
else
  cat >> "$TMPMAC" << EOF
/B5/field/corrections $CORR_DIR
/B5/field/slitValue $B gauss
EOF
fi

cat >> "$TMPMAC" << EOF
/B5/field/voltage $V volt
/run/printProgress 1000000
/run/beamOn $N
EOF

echo "=== Running: B=${B}G (at slit)  V=${V}V  N=${N}  mode=${MODE} ==="
./relsim "$TMPMAC"
rm -f "$TMPMAC"
echo "=== Done ==="
