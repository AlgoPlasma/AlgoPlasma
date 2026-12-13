const assert = require('node:assert/strict');
require('../source/_static/plasma_waves/wave-derivation-model.js');
require('../source/_static/plasma_waves/wave-bernstein-model.js');
require('../source/_static/plasma_waves/wave-drift-model.js');
const M = globalThis.DriftModel;
const near = (a,b) => assert.ok(Math.abs(a-b)<1e-8, a+' vs '+b);

for (const d of [0,.5,1.3]) {
  const a=M.orbit(0,d), b=M.orbit(1,d);
  near(b.x-a.x,2*Math.PI*d);
  near(b.y,a.y);
  const p=M.orbit(.25,d);
  near(p.x-p.center,1);
  near(p.y,0);
}
for (const t of [.25,.5,1.5,2]) {
  near(M.signal(t,1),1);
  near(M.signal(t,.5),M.signal(t,1.5));
}
near(M.signal(.5,0),-1);
near(M.signal(.5,.5),0);
near(M.restFrequency(1),1.285564857);
near(M.ionScale,.00308133936);
near(M.shifted(1,1.289,-M.restFrequency(1)),.003435143);
near(M.shifted(1,M.restFrequency(1)+M.ionScale,-M.restFrequency(1)),M.ionScale);
near(M.shifted(2,.75,-M.restFrequency(2))+M.restFrequency(2),1.5);
console.log('Passed drift orbit, two probes, signed branches and low-frequency scale.');

/* Plasma-wave contribution history.
 * 2026-12-08 19:31 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
