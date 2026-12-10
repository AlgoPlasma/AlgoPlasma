/* Perpendicular k, uniform crossed fields. Times are measured in electron
 * gyroperiods, lengths in thermal gyroradii unless labelled in wavelengths. */
(() => {
  'use strict';
  const B = globalThis.BernsteinModel;
  const twoPi = 2 * Math.PI;
  const {ME} = globalThis.PlasmaDerivationModel;
  const argonMass = 40 * 1.66053906660e-27;
  const ionScale = Math.sqrt(ME / argonMass) / Math.sqrt(1 + 1 / B.ratio ** 2);
  function orbit(turns, drift) {
    const center = twoPi * drift * turns;
    const circle = B.orbit(turns);
    return {center, x:center + circle.x, y:circle.y};
  }
  // The prescribed probe wave has q = 1 and omega/Omega = 1 in the ion frame.
  function signal(turns, speed) {
    return Math.cos(twoPi * (speed - 1) * turns);
  }
  function restFrequency(q) {
    return B.modeRoot(1, B.residues(q));
  }
  function shifted(q, drift, signedRest) {
    return q * drift + signedRest;
  }
  globalThis.DriftModel = {ionScale, orbit, signal, restFrequency, shifted};
})();

/* Plasma-wave contribution history.
 * 2026-12-08 19:31 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
