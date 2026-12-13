const assert = require('node:assert/strict');
require('../source/_static/plasma_waves/wave-derivation-model.js');
require('../source/_static/plasma_waves/wave-bernstein-model.js');
const M = globalThis.BernsteinModel;
function near(value, expected, tolerance) {
  assert.ok(Math.abs(value - expected) < tolerance, value+' vs '+expected);
}
near(M.period*1e9,3.57239,1e-5);
near(M.orbitRadius*1e3,0.56856,1e-5);
near(M.orbit(0.25).x,1,1e-14);
near(M.field(M.orbit(0).x,1),M.field(M.orbit(0.5).x,1),1e-14);

// Independent angular quadrature for both kinds of Bessel coefficients.
const angles=Array.from({length:1024},(_,i)=>2*Math.PI*(i+0.5)/1024);
const mean = fn => angles.reduce((sum,angle)=>sum+fn(angle),0)/angles.length;
for(const a of [0,0.2,1,3,4]) {
  for(let n=0;n<=6;n++) {
    near(M.bessel(n,a),mean(t=>Math.cos(a*Math.sin(t)-n*t)),1e-12);
  }
}
for(const q of [0.3,1,2,3]) {
  const weights=M.residues(q);
  let total=M.gyroWeight(0,q);
  for(let n=1;n<=32;n++) {
    const oracle=mean(t=>Math.exp(q*q*(Math.cos(t)-1))*Math.cos(n*t));
    near(M.gyroWeight(n,q),oracle,2e-14);
    total+=2*M.gyroWeight(n,q);
  }
  near(total,1,2e-13);
  for(let n=1;n<=3;n++) {
    const u=M.modeRoot(n,weights);
    assert.ok(n<u && u<n+1);
    near(M.dielectric(u,weights),0,2e-11);
    near(M.dielectric(-u,weights),M.dielectric(u,weights),1e-14);
  }
}
near(M.modeRoot(1,M.residues(1)),1.285564857,1e-9);
near(M.modeRoot(2,M.residues(1)),2.246292271,1e-9);
near(M.modeRoot(1,M.residues(0.0001)),Math.hypot(1,M.ratio),1e-7);
// Independent fine-step RK4 solution of the Lorentz equation in the travelling mode.
const track = M.electronTrack(Math.PI / 2, -0.75, 0.75, 0);
near(track[60].x, 2.29799391, 3e-5);
near(track[60].y, -0.00909976, 3e-5);
near(track[240].x, 1.62094660, 3e-5);
near(track[240].y, -0.75096781, 3e-5);
near(M.crest(1) - M.crest(0), 1.285564857, 1e-9);
near(M.wavePhase(2 * Math.PI * M.crest(0.5), 0.5), 0, 1e-14);
console.log('Bernstein orbit, harmonic weights, branch roots and upper hybrid limit passed.');

/* Plasma-wave contribution history.
 * 2026-12-08 09:40 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 18:30 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
