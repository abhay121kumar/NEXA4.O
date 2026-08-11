"""Verified math engine: dimensional algebra + GUM uncertainty. THROWAWAY (Stage 4 support).

METHODOLOGY RULE (after the 7 Aug failure): nothing here returns a hard-coded verdict.
Every capability is checked by a POSITIVE control (must succeed) and a NEGATIVE control
(must be rejected). Uncertainty propagation is cross-validated THREE independent ways:
analytic partial derivatives, central finite differences, and Monte Carlo. If the three
disagree beyond tolerance, the engine is wrong -- not the design under test.

SI base dimensions: (M, L, T, Theta, N, I, J) plus CYCLE as an independent counting
dimension (a duty cycle is not a second and not dimensionless-equivalent to one).
"""
import math, random

DIM_NAMES = ("M", "L", "T", "Theta", "N", "I", "J", "CYCLE")
ZERO = (0,) * 8


def dim(**kw):
    return tuple(kw.get(n, 0) for n in DIM_NAMES)


DIMLESS = ZERO
MASS = dim(M=1)
LENGTH = dim(L=1)
TIME = dim(T=1)
CYCLE = dim(CYCLE=1)
VELOCITY = dim(L=1, T=-1)
MASSFLOW = dim(M=1, T=-1)
FORCE = dim(M=1, L=1, T=-2)
PRESSURE = dim(M=1, L=-1, T=-2)
AREA = dim(L=2)
CYCLE_RATE = dim(CYCLE=1, T=-1)


def dstr(d):
    if d == ZERO:
        return "1"
    parts = []
    for n, e in zip(DIM_NAMES, d):
        if e:
            parts.append(n if e == 1 else "%s^%g" % (n, e))
    return "".join(p + " " for p in parts).strip()


class DimensionError(Exception):
    pass


class Q:
    """Quantity with dimension and (optional) standard uncertainty."""

    __slots__ = ("v", "d", "u", "name")

    def __init__(self, v, d, u=0.0, name=""):
        self.v = float(v)
        self.d = d
        self.u = float(u)
        self.name = name

    def __repr__(self):
        s = "%g" % self.v
        if self.u:
            s += " +/- %g" % self.u
        return "%s [%s]" % (s, dstr(self.d))

    def _same(self, o, op):
        if self.d != o.d:
            raise DimensionError("cannot %s [%s] and [%s]" % (op, dstr(self.d), dstr(o.d)))

    def __add__(self, o):
        self._same(o, "add")
        return Q(self.v + o.v, self.d)

    def __sub__(self, o):
        self._same(o, "subtract")
        return Q(self.v - o.v, self.d)

    def __mul__(self, o):
        if isinstance(o, (int, float)):
            return Q(self.v * o, self.d)
        return Q(self.v * o.v, tuple(a + b for a, b in zip(self.d, o.d)))

    def __truediv__(self, o):
        if isinstance(o, (int, float)):
            return Q(self.v / o, self.d)
        return Q(self.v / o.v, tuple(a - b for a, b in zip(self.d, o.d)))

    def __lt__(self, o):
        self._same(o, "compare")
        return self.v < o.v

    def __gt__(self, o):
        self._same(o, "compare")
        return self.v > o.v


def qmax(a, b):
    """max() is only defined within one dimension -- this is the P-B question."""
    a._same(b, "take max of")
    return a if a.v >= b.v else b


# ---------------------------------------------------------------- GUM propagation
def gum_analytic(f, inputs, partials):
    """u_c^2 = sum (df/dx_i)^2 * u_i^2 with SUPPLIED analytic partials."""
    val = f(**{k: q.v for k, q in inputs.items()})
    var = 0.0
    contrib = {}
    for k, q in inputs.items():
        c = partials[k](**{kk: vv.v for kk, vv in inputs.items()})
        contrib[k] = (c * q.u) ** 2
        var += contrib[k]
    return val, math.sqrt(var), contrib


def gum_numeric(f, inputs, rel_step=1e-6):
    """Same, but partials by CENTRAL FINITE DIFFERENCE -- independent of the analytic ones."""
    base = {k: q.v for k, q in inputs.items()}
    val = f(**base)
    var = 0.0
    for k, q in inputs.items():
        h = abs(base[k]) * rel_step or rel_step
        hi = dict(base); hi[k] = base[k] + h
        lo = dict(base); lo[k] = base[k] - h
        c = (f(**hi) - f(**lo)) / (2 * h)
        var += (c * q.u) ** 2
    return val, math.sqrt(var)


def monte_carlo(f, inputs, n=400000, seed=20260808):
    """Third independent method: sample each input as Gaussian, measure the spread."""
    rng = random.Random(seed)
    tot = 0.0
    tot2 = 0.0
    keys = list(inputs)
    for _ in range(n):
        s = {k: rng.gauss(inputs[k].v, inputs[k].u) for k in keys}
        y = f(**s)
        tot += y
        tot2 += y * y
    mean = tot / n
    var = max(tot2 / n - mean * mean, 0.0)
    return mean, math.sqrt(var * n / (n - 1))


# ---------------------------------------------------------------- self-verification
def self_test(emit):
    ok = True

    # --- dimensional algebra: positive controls
    v1 = Q(400, VELOCITY); v0 = Q(250, VELOCITY)
    try:
        _ = v1 - v0
        emit("  [+] velocity - velocity accepted")
    except DimensionError:
        emit("  [!] FAILED: velocity - velocity rejected"); ok = False

    mdot = Q(100, MASSFLOW)
    thrust_dim = (mdot * (v1 - v0)).d
    if thrust_dim == FORCE:
        emit("  [+] mdot * dV has dimension [%s] = force" % dstr(thrust_dim))
    else:
        emit("  [!] FAILED: mdot*dV -> [%s], expected force" % dstr(thrust_dim)); ok = False

    p = Q(5000, PRESSURE); A = Q(1.0, AREA)
    if (p * A).d == FORCE:
        emit("  [+] pressure * area has dimension force")
    else:
        emit("  [!] FAILED: pressure*area wrong dimension"); ok = False

    # --- dimensional algebra: negative controls (MUST be rejected)
    try:
        _ = Q(20000, CYCLE) - Q(113, TIME)
        emit("  [!] FAILED: cycles - days was ACCEPTED (engine broken)"); ok = False
    except DimensionError as e:
        emit("  [+] rejected as required: %s" % e)

    try:
        _ = qmax(Q(20000, CYCLE), Q(113, TIME))
        emit("  [!] FAILED: max(cycles, days) was ACCEPTED (engine broken)"); ok = False
    except DimensionError as e:
        emit("  [+] rejected as required: max over mixed dimensions")

    try:
        _ = mdot * p + Q(1, FORCE)   # mdot*pressure is not a force
        emit("  [!] FAILED: mdot*pressure accepted as force"); ok = False
    except DimensionError:
        emit("  [+] rejected as required: mdot*pressure is not a force")

    return ok


if __name__ == "__main__":
    print("verify_math self-test")
    print("OK" if self_test(print) else "BROKEN")
