import numpy as np
import os
import re
import pandas as pd
import allantools
import matplotlib.pyplot as plt
from scipy.optimize import curve_fit

# ── 1. LOAD DATA ──────────────────────────────────────────
df = pd.read_csv('./example/imu_20260625_231624.csv')
SAMPLE_RATE = 100.0  # Hz — match your Arduino delay()

axes = {

    'Ax': 'Accel X (m/s²)',
    'Ay': 'Accel Y (m/s²)',
    'Az': 'Accel Z (m/s²)',
    'Gx': 'Gyro X (rad/s)',
    'Gy': 'Gyro Y (rad/s)',
    'Gz': 'Gyro Z (rad/s)',
}

# ── 2. COMPUTE OADEV ──────────────────────────────────────
def compute_oadev(data, rate):
    taus, adevs, errors, _ = allantools.oadev(
        data,
        rate=rate,
        data_type='freq',   # raw rate data (not integrated)
        taus='decade'       # log-spaced tau values
    )
    return taus, adevs, errors


# ── 3. EXTRACT N AND B ────────────────────────────────────
def extract_N_and_B(taus, adevs):
    """
    N: read OADEV at tau = 1s  (slope -1/2 region)
    B: read minimum of curve   (slope 0 region)
       then correct by factor 0.664
    """
    log_taus  = np.log10(taus)
    log_adevs = np.log10(adevs)

    # ── Extract N ──
    # Fit a line of slope -0.5 to the early (short tau) region
    # Use first 30% of tau range
    n_fit = max(3, int(0.3 * len(taus)))
    slope_region = slice(0, n_fit)

    coeffs = np.polyfit(
        log_taus[slope_region],
        log_adevs[slope_region],
        1
    )
    # N = OADEV value at tau=1 on the fitted -0.5 slope line
    # y-intercept of line: log10(N) = coeffs[1]
    N = 10 ** coeffs[1]

    # verify slope is close to -0.5
    slope = coeffs[0]

    # ── Extract B ──
    # B is at the minimum of the OADEV curve
    # corrected by factor sqrt(2*ln2/pi) ≈ 0.664
    idx_min = np.argmin(adevs)
    B_raw   = adevs[idx_min]
    B       = B_raw / 0.664   # correction factor

    return N, B, slope, idx_min


# ── 4. PLOT + ANNOTATE ────────────────────────────────────
def plot_oadev(taus, adevs, errors, N, B, 
               idx_min, label):

    fig, ax = plt.subplots(figsize=(10, 6))

    # OADEV curve with confidence bounds
    ax.loglog(taus, adevs, 'b-', linewidth=2, label='OADEV')
    ax.fill_between(taus,
                    adevs - errors,
                    adevs + errors,
                    alpha=0.2, color='blue',
                    label='Confidence bounds')

    # N line (slope -1/2)
    tau_line = np.logspace(
        np.log10(taus[0]),
        np.log10(taus[-1]), 100
    )
    N_line = N / np.sqrt(tau_line)
    ax.loglog(tau_line, N_line, 'r--',
              linewidth=1.5, label=f'N fit (slope -½)')

    # N point at tau=1
    ax.loglog(1, N, 'ro', markersize=10,
              label=f'N = {N:.3e}')
    ax.annotate(f'  N={N:.3e}',
                xy=(1, N), fontsize=9, color='red')

    # B point at minimum
    B_marked = adevs[idx_min]
    ax.loglog(taus[idx_min], B_marked, 'g^',
              markersize=10,
              label=f'B = {B:.3e} (min/0.664)')
    ax.annotate(f'  B={B:.3e}',
                xy=(taus[idx_min], B_marked),
                fontsize=9, color='green')

    ax.set_xlabel('Averaging time τ (s)', fontsize=12)
    ax.set_ylabel('Allan Deviation σ(τ)', fontsize=12)
    ax.set_title(f'OADEV — {label}', fontsize=13)
    ax.legend(fontsize=9)
    ax.grid(True, which='both', alpha=0.4)
    plt.tight_layout()
    safe_label = re.sub(r'[^A-Za-z0-9_]+', '_', label.replace(' ', '_')).strip('_')
    out_path = f'oadev_{safe_label}.png'
    if not os.path.exists(out_path):
        plt.savefig(out_path, dpi=150)
    plt.show()
    return fig


# ── 5. RUN PIPELINE FOR ALL AXES ─────────────────────────
results = {}

print(f"\n{'='*60}")
print(f"{'Axis':<12} {'N':>15} {'B':>15} {'Slope':>10}")
print(f"{'='*60}")

for col, label in axes.items():
    data = df[col].dropna().values

    # Remove mean (centre the data)
    # For accel Z: subtract gravity so it's noise only
    if col == 'az':
        data = data - np.mean(data)

    taus, adevs, errors = compute_oadev(data, SAMPLE_RATE)
    N, B, slope, idx_min = extract_N_and_B(taus, adevs)

    results[col] = {
        'N': N, 'B': B,
        'taus': taus, 'adevs': adevs,
        'errors': errors, 'slope': slope
    }

    plot_oadev(taus, adevs, errors, N, B,
               idx_min, label)

    unit_N = 'rad/√s' if col.startswith('G') else 'm/s/√s'
    unit_B = 'rad/s'  if col.startswith('G') else 'm/s²'
    print(f"{label:<12}  "
          f"N={N:.3e} {unit_N}  "
          f"B={B:.3e} {unit_B}  "
          f"slope={slope:.3f}")

print(f"{'='*60}\n")


# ── 6. EXPORT RESULTS TABLE ───────────────────────────────
rows = []
for col, res in results.items():
    is_gyro = col.startswith('G')
    rows.append({
        'Sensor': 'Gyro' if is_gyro else 'Accel',
        'Axis': col[-1].upper(),
        'N': res['N'],
        'B': res['B'],
        'N_unit': 'rad/√s' if is_gyro else 'm/s/√s',
        'B_unit': 'rad/s'  if is_gyro else 'm/s²',
        'fit_slope': res['slope']
    })

results_df = pd.DataFrame(rows)
results_df.to_csv('mpu6050_noise_params.csv', index=False)
print("Results saved to mpu6050_noise_params.csv")
print(results_df.to_string(index=False))


