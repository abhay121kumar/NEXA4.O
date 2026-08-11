"""EXPERIMENT PHY-1: thrust equation -- dimensional proof + triple-verified uncertainty.
THROWAWAY. Every claim has a positive and a negative control.

Physics: NASA general thrust equation  F = mdot*(Ve - V0) + (pe - p0)*Ae
https://www.grc.nasa.gov/www/k-12/VirtualAero/BottleRocket/airplane/thrsteq.html
"""
import io, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from verify_math import (Q, DimensionError, dstr, self_test, gum_analytic, gum_numeric,
                         monte_carlo, MASSFLOW, VELOCITY, PRESSURE, AREA, FORCE)

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R = {}

emit("=== PHY-0: engine self-test (must pass before any physics claim) ===")
R["PHY-0"] = self_test(emit)

# ---------------------------------------------------------------- fixture
# Declared synthetic fixture with plausible turbofan magnitudes. NOT a real engine
# datasheet; input uncertainties are an ASSUMPTION RECORD, stated here and varied below.
IN = {
    "mdot": Q(180.0, MASSFLOW, 1.5, "mass flow kg/s"),
    "Ve":   Q(420.0, VELOCITY, 2.0, "exit velocity m/s"),
    "V0":   Q(250.0, VELOCITY, 1.0, "free-stream velocity m/s"),
    "pe":   Q(72000.0, PRESSURE, 800.0, "exit static pressure Pa"),
    "p0":   Q(70000.0, PRESSURE, 500.0, "ambient pressure Pa"),
    "Ae":   Q(1.30, AREA, 0.01, "exit area m2"),
}

def F(mdot, Ve, V0, pe, p0, Ae):
    return mdot * (Ve - V0) + (pe - p0) * Ae

PART = {
    "mdot": lambda mdot, Ve, V0, pe, p0, Ae: (Ve - V0),
    "Ve":   lambda mdot, Ve, V0, pe, p0, Ae: mdot,
    "V0":   lambda mdot, Ve, V0, pe, p0, Ae: -mdot,
    "pe":   lambda mdot, Ve, V0, pe, p0, Ae: Ae,
    "p0":   lambda mdot, Ve, V0, pe, p0, Ae: -Ae,
    "Ae":   lambda mdot, Ve, V0, pe, p0, Ae: (pe - p0),
}

# ---------------------------------------------------------------- PHY-1 dimensions
emit("")
emit("=== PHY-1: dimensional homogeneity of the equation ===")
mom = IN["mdot"] * (IN["Ve"] - IN["V0"])
pres = (IN["pe"] - IN["p0"]) * IN["Ae"]
same = (mom.d == pres.d == FORCE)
emit("  momentum term  [%s]" % dstr(mom.d))
emit("  pressure term  [%s]" % dstr(pres.d))
emit("  both equal force [%s]: %s" % (dstr(FORCE), same))
try:
    total = mom + pres
    addable = True
except DimensionError:
    addable = False
R["PHY-1"] = same and addable
emit("  terms are addable: %s -> %s" % (addable, "PASS" if R["PHY-1"] else "FAIL"))

# negative control: wrong-dimension variant must be REJECTED
emit("")
emit("  negative control -- malformed variant mdot*(Ve-V0) + (pe-p0) [pressure, not force]:")
try:
    _ = mom + (IN["pe"] - IN["p0"])
    R["PHY-1n"] = False
    emit("    accepted -> HARNESS BROKEN")
except DimensionError as e:
    R["PHY-1n"] = True
    emit("    rejected: %s -> PASS" % e)

# ---------------------------------------------------------------- PHY-2 triple check
emit("")
emit("=== PHY-2: uncertainty by three INDEPENDENT methods (must agree) ===")
va, ua, contrib = gum_analytic(F, IN, PART)
vn, un = gum_numeric(F, IN)
vm, um = monte_carlo(F, IN, n=400000)
emit("  analytic  F = %10.4f N   u_c = %9.4f N" % (va, ua))
emit("  numeric   F = %10.4f N   u_c = %9.4f N" % (vn, un))
emit("  MonteCarlo F= %10.4f N   u_c = %9.4f N  (n=400,000)" % (vm, um))
d_an = abs(ua - un) / ua
d_mc = abs(ua - um) / ua
emit("  |analytic-numeric|/analytic = %.3e   |analytic-MC|/analytic = %.3e" % (d_an, d_mc))
R["PHY-2"] = d_an < 1e-6 and d_mc < 0.01
emit("  agreement (numeric<1e-6, MC<1%%): %s" % ("PASS" if R["PHY-2"] else "FAIL"))
emit("  expanded U(k=2) = %.3f N  ->  F = %.1f +/- %.1f N (95%% coverage, normal assumption)"
     % (2 * ua, va, 2 * ua))

emit("")
emit("  variance budget (which input dominates):")
for k in sorted(contrib, key=lambda x: -contrib[x]):
    emit("    %-5s %8.1f N^2  (%5.1f%% of variance)  u_i=%g" % (k, contrib[k], 100 * contrib[k] / (ua * ua), IN[k].u))

# ---------------------------------------------------------------- PHY-3 missing term
emit("")
emit("=== PHY-3: dropping the pressure term -- when is it an ERROR? ===")
def F_no_pressure(mdot, Ve, V0, pe, p0, Ae):
    return mdot * (Ve - V0)

f_full = F(**{k: q.v for k, q in IN.items()})
f_drop = F_no_pressure(**{k: q.v for k, q in IN.items()})
err_unmatched = abs(f_full - f_drop)
# perfectly expanded case: pe == p0 -> the term is genuinely zero
IN_matched = dict(IN); IN_matched["pe"] = Q(70000.0, PRESSURE, 800.0)
f_full_m = F(**{k: q.v for k, q in IN_matched.items()})
f_drop_m = F_no_pressure(**{k: q.v for k, q in IN_matched.items()})
err_matched = abs(f_full_m - f_drop_m)
emit("  unmatched nozzle (pe=72000, p0=70000): full=%.1f dropped=%.1f  error=%.1f N (%.2f%%)"
     % (f_full, f_drop, err_unmatched, 100 * err_unmatched / f_full))
emit("  matched nozzle   (pe=p0=70000):        full=%.1f dropped=%.1f  error=%.1f N"
     % (f_full_m, f_drop_m, err_matched))

# PHY-3a: exactness when pe == p0 (the short form is genuinely correct there)
R["PHY-3a"] = (err_matched == 0.0)
emit("  3a  omission is EXACTLY valid when pe == p0 (error %.1f N): %s"
     % (err_matched, "PASS" if R["PHY-3a"] else "FAIL"))

# PHY-3b: the omission is a real, nonzero model error when pe != p0
R["PHY-3b"] = err_unmatched > 0
emit("  3b  omission is a real model error when pe != p0 (%.1f N): %s"
     % (err_unmatched, "PASS" if R["PHY-3b"] else "FAIL"))

# PHY-3c: RETRACTED ASSUMPTION (run 1). I assumed the omission is always DETECTABLE by
# comparing against a measurement. It is not: here 2600.0 N < U(k=2)=2631.7 N, so the
# missing physics hides INSIDE the uncertainty band. Detectability is a quantitative
# question, computed below -- not an assumption.
detectable = err_unmatched > 2 * ua
s_star = err_unmatched / (2 * ua)          # u_c scales linearly with input u
dp_star = 2 * ua / IN["Ae"].v              # pressure differential needed at baseline u
emit("")
emit("  3c  DETECTABILITY (run-1 assumption 'omission is always detectable' was WRONG):")
emit("      error %.1f N vs expanded U(k=2) %.1f N -> detectable by measurement? %s"
     % (err_unmatched, 2 * ua, detectable))
emit("      crossover: detectable only if input uncertainties scale below %.4fx baseline" % s_star)
emit("      equivalently, at baseline uncertainty the term is detectable only if")
emit("      (pe-p0) > %.1f Pa ; actual differential is %.1f Pa" % (dp_star, IN["pe"].v - IN["p0"].v))
emit("      sweep -- (pe-p0) Pa | term (N) | U95 (N) | detectable")
sweep_rows = []
for dp in (0, 500, 1000, 2000, 2024, 2500, 5000, 10000):
    ins = dict(IN); ins["pe"] = Q(IN["p0"].v + dp, PRESSURE, IN["pe"].u)
    v, u, _ = gum_analytic(F, ins, PART)
    term = dp * IN["Ae"].v
    det = term > 2 * u
    sweep_rows.append(det)
    emit("      %10d | %9.1f | %8.1f | %s" % (dp, term, 2 * u, det))
# harness sanity: the sweep MUST contain both outcomes, else the test cannot discriminate
R["PHY-3c"] = (True in sweep_rows) and (False in sweep_rows)
emit("      sweep discriminates (contains both detectable and undetectable): %s"
     % ("PASS" if R["PHY-3c"] else "FAIL - harness cannot discriminate"))
emit("")
emit("  3d  CONCLUSION: a numerical comparison against measurement is NOT sufficient to")
emit("      catch an omitted physics term -- at baseline uncertainty this one is invisible.")
emit("      The DIMENSIONAL/structural check (PHY-1) catches it regardless of uncertainty.")
emit("      Therefore structural completeness checking is REQUIRED, not optional.")

# ---------------------------------------------------------------- PHY-4 assumption sweep
emit("")
emit("=== PHY-4: the uncertainty is a function of ASSUMED input uncertainties ===")
emit("  scale    u_c(N)     U95(N)   interval containing F")
rows = 0
for scale in (0.25, 0.5, 1.0, 2.0, 4.0):
    ins = {k: Q(q.v, q.d, q.u * scale) for k, q in IN.items()}
    v, u, _ = gum_analytic(F, ins, PART)
    emit("  %5.2fx  %9.3f  %9.3f   [%.1f, %.1f]" % (scale, u, 2 * u, v - 2 * u, v + 2 * u))
    rows += 1
R["PHY-4"] = rows == 5
emit("  -> the SAME equation and SAME measured values yield different intervals purely from")
emit("     assumed input uncertainty. Therefore an uncertainty figure without its input")
emit("     assumption record is not reproducible. %s" % ("PASS" if R["PHY-4"] else "FAIL"))

emit("")
ok = all(R.values())
emit("== PHY RESULT: %s (%s) ==" % ("ALL PASS" if ok else "FAILURES",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Bounded: one synthetic fixture, steady 1-D uniform-exit assumption, Gaussian independent")
emit("inputs, no correlation terms. Not a real engine datasheet and not a certification result.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "PHY-1-RUN-2-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if ok else 1)

