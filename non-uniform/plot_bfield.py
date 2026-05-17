#!/usr/bin/env python3
"""Plot 2D B-field maps from 1D measurement slices using additive decomposition."""

import numpy as np
import matplotlib.pyplot as plt
from scipy.interpolate import interp1d
import pandas as pd

# --- Load and average duplicate measurements ---
df_R = pd.read_csv("varying_R.csv")
df_phi = pd.read_csv("varying_phi.csv")
df_z = pd.read_csv("varying_z.csv")

avg_R = df_R.groupby("R")["B"].mean().sort_index()
avg_phi = df_phi.groupby("phi")["B"].mean().sort_index()
avg_z = df_z.groupby("z")["B"].mean().sort_index()

# --- Build interpolators (clamp at boundaries) ---
phi_min, phi_max = avg_phi.index.min(), avg_phi.index.max()

interp_R_raw = interp1d(avg_R.index, avg_R.values, kind="cubic", bounds_error=False,
                         fill_value=(avg_R.values[0], avg_R.values[-1]))
interp_phi_raw = interp1d(avg_phi.index, avg_phi.values, kind="cubic", bounds_error=False,
                           fill_value=(avg_phi.values[0], avg_phi.values[-1]))
interp_z_raw = interp1d(avg_z.index, avg_z.values, kind="linear", bounds_error=False,
                         fill_value=(avg_z.values[0], avg_z.values[-1]))

mean_R = avg_R.values.mean()
mean_phi = avg_phi.values.mean()
mean_z = avg_z.values.mean()
B0 = (mean_R + mean_phi + mean_z) / 3.0


def interp_phi_full(phi_deg):
    """Interpolate B_phi for any angle, linearly blending through the unmeasured gap.

    Measured range: [phi_min, phi_max] = [-86.5, 66.5] deg.
    Gap: 66.5 -> 180/-180 -> -86.5 (207 deg).
    """
    phi_deg = np.asarray(phi_deg, dtype=float)
    result = np.empty_like(phi_deg)

    in_range = (phi_deg >= phi_min) & (phi_deg <= phi_max)
    result[in_range] = interp_phi_raw(phi_deg[in_range])

    # For the gap, linearly blend from B(phi_max) to B(phi_min)
    B_lo = float(interp_phi_raw(phi_min))   # B at -86.5 deg
    B_hi = float(interp_phi_raw(phi_max))   # B at +66.5 deg

    out = ~in_range
    if np.any(out):
        # Convert to [0, 360) for wrap-safe arithmetic
        p360 = phi_deg[out] % 360
        max360 = phi_max % 360              # 66.5
        min360 = phi_min % 360              # 273.5
        gap_size = (min360 - max360) % 360  # 207
        dist = (p360 - max360) % 360
        frac = np.clip(dist / gap_size, 0, 1)
        result[out] = B_hi + frac * (B_lo - B_hi)

    return result


def B_model(R, phi_deg, z):
    """Additive B-field model from 1D slices. R in cm, phi in deg, z in cm."""
    return (B0
            + (interp_R_raw(R) - mean_R)
            + (interp_phi_full(phi_deg) - mean_phi)
            + (interp_z_raw(np.abs(z)) - mean_z))


# --- Common plot settings ---
plt.rcParams.update({
    "font.family": "serif",
    "font.size": 11,
    "axes.labelsize": 13,
    "axes.titlesize": 14,
    "figure.dpi": 200,
})
RADIUS = 25  # cm
N = 500

# ============================================================
# Plot 1: xy plane at z=0, within 25 cm radius
# ============================================================
x1d = np.linspace(-RADIUS, RADIUS, N)
y1d = np.linspace(-RADIUS, RADIUS, N)
X, Y = np.meshgrid(x1d, y1d)
R_xy = np.sqrt(X**2 + Y**2)
phi_xy = np.degrees(np.arctan2(Y, X))

mask_xy = R_xy > RADIUS
R_xy_safe = np.clip(R_xy, 0.5, None)

B_xy = B_model(R_xy_safe, phi_xy, 0.0)
B_xy[mask_xy] = np.nan

fig1, ax1 = plt.subplots(figsize=(6.5, 5.5))
im1 = ax1.pcolormesh(X, Y, B_xy, cmap="RdYlBu_r", shading="auto", rasterized=True)
fig1.colorbar(im1, ax=ax1, label=r"$|\mathbf{B}|$ [G]", pad=0.02)
ax1.set_xlabel("$x$ [cm]")
ax1.set_ylabel("$y$ [cm]")
ax1.set_aspect("equal")
ax1.set_xlim(-RADIUS, RADIUS)
ax1.set_ylim(-RADIUS, RADIUS)
fig1.tight_layout()
fig1.savefig("/Users/liam/Code/8.13/latex/exp2_oral/figs/b_field_xy.png", bbox_inches="tight")
vmin_xy, vmax_xy = np.nanmin(B_xy), np.nanmax(B_xy)
print(f"Saved b_field_xy.png  (B range: {vmin_xy:.1f} – {vmax_xy:.1f} G)")

# ============================================================
# Plot 2: xz plane at y=9 cm, within 25 cm radius sphere
# ============================================================
max_xz = np.sqrt(RADIUS**2 - 9**2)  # ~23.3 cm
x2d = np.linspace(-max_xz, max_xz, N)
z2d = np.linspace(-max_xz, max_xz, N)
Xxz, Zxz = np.meshgrid(x2d, z2d)
R_xz = np.sqrt(Xxz**2 + 9.0**2)
phi_xz = np.degrees(np.arctan2(9.0, Xxz))

mask_xz = (Xxz**2 + Zxz**2) > (RADIUS**2 - 9**2)
R_xz_safe = np.clip(R_xz, 0.5, None)

B_xz = B_model(R_xz_safe, phi_xz, Zxz)
B_xz[mask_xz] = np.nan

fig2, ax2 = plt.subplots(figsize=(6.5, 5.5))
im2 = ax2.pcolormesh(Xxz, Zxz, B_xz, cmap="RdYlBu_r", shading="auto", rasterized=True)
fig2.colorbar(im2, ax=ax2, label=r"$|\mathbf{B}|$ [G]", pad=0.02)
ax2.set_xlabel("$x$ [cm]")
ax2.set_ylabel("$z$ [cm]")
ax2.set_aspect("equal")
ax2.set_xlim(-max_xz, max_xz)
ax2.set_ylim(-max_xz, max_xz)
fig2.tight_layout()
fig2.savefig("/Users/liam/Code/8.13/latex/exp2_oral/figs/b_field_xz.png", bbox_inches="tight")
vmin_xz, vmax_xz = np.nanmin(B_xz), np.nanmax(B_xz)
print(f"Saved b_field_xz.png  (B range: {vmin_xz:.1f} – {vmax_xz:.1f} G)")

plt.close("all")
