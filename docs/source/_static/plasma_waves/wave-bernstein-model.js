/* Perpendicular electrostatic electron modes in a uniform, stationary Maxwellian.
 * q = k v_T / Omega, u = omega / Omega and R = omega_pe / Omega.
 * The lesson uses 0.3 <= q <= 3, 0 <= a <= 4 and the first three pole intervals.
 */
(() => {
  'use strict';
  const ratio = 1.5;
  const twoPi = 2 * Math.PI;
  const {E, ME} = globalThis.PlasmaDerivationModel;
  const gyrofrequency = E * 0.010 / ME; // B = 10 mT, angular frequency in rad/s.
  const period = twoPi / gyrofrequency;
  const orbitRadius = 1e6 / gyrofrequency; // v_perp = 1 mm/ns.

  function orbit(turns) {
    const angle = twoPi * turns;
    return {x: Math.sin(angle), y: -Math.cos(angle)}; // In single-electron radii.
  }
  function field(x, a) {
    return Math.cos(Math.PI / 4 + a * x);
  }
  // Integer-order series for J_n or I_n on the small, bounded lesson domain.
  function bessel(n, x, modified = false) {
    let term = 1;
    for (let j = 1; j <= n; j++) term *= x / (2 * j);
    let sum = term;
    const factor = (modified ? 1 : -1) * x * x / 4;
    for (let j = 1; j <= 80; j++) {
      term *= factor / (j * (n + j));
      sum += term;
      if (Math.abs(term) <= 1e-16 * Math.max(1, Math.abs(sum))) break;
    }
    return sum;
  }
  function gyroWeight(n, q) {
    const b = q * q;
    return Math.exp(-b) * bessel(n, b, true);
  }
  function residues(q) {
    return Array.from({length: 32}, (_, i) => {
      const n = i + 1;
      return 2 * ratio ** 2 * n ** 2 * gyroWeight(n,q) / q ** 2;
    });
  }
  function dielectric(u, weights) {
    let value = 1;
    for (let j = 0; j < weights.length; j++) {
      const n = j + 1;
      value -= weights[j] / ((u - n) * (u + n));
    }
    return value;
  }
  function modeRoot(n, weights) {
    // D increases between adjacent positive poles. Never evaluate at either pole.
    let lo = n, hi = n + 1;
    for (let j = 0; j < 55; j++) {
      const mid = (lo + hi) / 2;
      if (mid === lo || mid === hi) break;
      if (dielectric(mid,weights) < 0) lo = mid;
      else hi = mid;
    }
    return (lo + hi) / 2;
  }
  // One travelling eigenmode at q = 1. Use kx, ky, Omega*t and kv/Omega as units.
  const waveFrequency = modeRoot(1, residues(1));
  const densityAmplitude = 0.03;
  const crest = turns => 0.25 + waveFrequency * turns; // In wavelengths.
  const wavePhase = (kx, turns) => kx - twoPi * crest(turns);
  function electronTrack(x, y, vx, vy, steps = 240) {
    const points = [{x, y}];
    const dt = twoPi / steps, sine = Math.sin(dt), cosine = Math.cos(dt);
    // Poisson: E is proportional to -sin(phase). The electron charge is negative.
    const kick = (kx, turns) => 0.5 * dt * ratio ** 2 * densityAmplitude * Math.sin(wavePhase(kx, turns));
    for (let j = 0; j < steps; j++) {
      vx += kick(x, j / steps);
      // Exact uniform-field gyration between the two half electric impulses.
      x += sine * vx - (1 - cosine) * vy;
      y += (1 - cosine) * vx + sine * vy;
      const nextVx = cosine * vx - sine * vy;
      vy = sine * vx + cosine * vy;
      vx = nextVx + kick(x, (j + 1) / steps);
      points.push({x, y});
    }
    return points;
  }

  globalThis.BernsteinModel = {ratio, period, orbitRadius, orbit, field, bessel,
    gyroWeight, residues, dielectric, modeRoot, crest, wavePhase, densityAmplitude, electronTrack};
})();

/* Plasma-wave contribution history.
 * 2026-12-08 09:40 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 18:30 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
