const assert = require('node:assert/strict');
require('../source/_static/plasma_waves/wave-derivation-model.js');
require('../source/_static/plasma_waves/wave-ion-acoustic.js');
require('../source/_static/plasma_waves/wave-turbulence.js');
const {mode,sumModes,envelope,estimate} = IonTurbulence;
const c = IonAcoustic.soundSpeed(4, IonAcoustic.argon);
function near(actual,expected) {
  assert.ok(Math.abs(actual-expected)<1e-10, actual+' vs '+expected);
}
for (let j=1;j<=8;j++) {
  const wavelength=0.12/j, direction=j%2?1:-1;
  near(mode(j,0.037,0),mode(j,0.037+wavelength,0));
  near(mode(j,0.037,0),mode(j,0.037+direction*c*1e-5,1e-5));
  near(sumModes(j,0.09,1e-5)-sumModes(j-1,0.09,1e-5),mode(j,0.09,1e-5));
}
for (const gamma of [-0.6,0,0.4,0.6]) {
  const a=envelope(gamma,1),b=envelope(gamma,3);
  near(estimate(a,b,2),gamma);
  near(estimate(a*a,b*b,2)/2,gamma);
}
// Compare physical times at matched phase without changing the older time controls.
const pair = 'particle-pair', figures = globalThis.WaveLessonFigure;
assert.equal(figures.valueText('time',2,pair),'50%');
assert.equal(figures.valueText('time',2,'pulse-pair'),'5.0 µs');
assert.match(figures.reading(pair,{time:4},true),/3\.51 ns.*19\.33 µs/);
assert.match(figures.reading(pair,{time:2},false),/1\.75 ns.*9\.66 µs/);
console.log('Acoustic wavelengths, propagation, fixed-mode sums and amplitude/power growth rates passed.');

/* Plasma-wave contribution history.
 * 2026-12-07 10:22 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 09:19 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
