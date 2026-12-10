const assert = require('node:assert/strict');
require('../source/_static/plasma_waves/wave-ion-acoustic.js');
const {soundSpeed, pulse, labSpeeds, phaseRatio, argon, xenon, probe, center} = IonAcoustic;
const c = soundSpeed(4, argon);
function near(actual, expected, tolerance) {
  assert.ok(Math.abs(actual-expected)<=tolerance, actual+' vs '+expected);
}
near(c,3108.3,1);
near(soundSpeed(4,xenon)/c,Math.sqrt(argon/xenon),1e-12);
near(soundSpeed(1,argon),c/2,1e-9);
near(phaseRatio(0),1,1e-12);
near(phaseRatio(1),1/Math.sqrt(2),1e-12);
near(pulse(center,0,4,argon).density,0.04,1e-12);
for(const x of [0.055,0.06,0.067]) {
  near(pulse(x,0,4,argon).velocity,0,1e-12);
  for(const t of [0,0.7e-6,2.3e-6]){
    const dx=1e-7,dt=1e-10;
    const l=pulse(x-dx,t,4,argon), r=pulse(x+dx,t,4,argon);
    const prev=pulse(x,t-dt,4,argon), next=pulse(x,t+dt,4,argon);
    const dn=(r.density-l.density)/(2*dx);
    near((next.density-prev.density)/(2*dt),-(r.velocity-l.velocity)/(2*dx),1e-4);
    near((next.velocity-prev.velocity)/(2*dt),-c*c*dn,0.2);
    near(pulse(x,t,4,argon).field,-4*dn,1e-7);
  }
}
assert.ok(pulse(center+0.007,0,4,argon).field>0);
assert.ok(pulse(center-0.007,0,4,argon).field<0);
for(const mass of [argon,xenon]) {
  const transit=(probe-center)/soundSpeed(4,mass);
  const recorded=Array.from({length:5001},(_,i)=>pulse(probe,i*1e-8,4,mass).density);
  near(recorded.indexOf(Math.max(...recorded))*1e-8,transit,1e-8);
}
for (const bias of [-1.5,-1.1,-1,-0.4,0,0.4,1,1.1,1.5]) {
  for (const x of [center-0.003,center,center+0.005]) {
    const initial = pulse(x,0,4,argon,bias);
    near(initial.density,pulse(x,0,4,argon).density,1e-12);
    near(initial.velocity,bias*c*initial.density,1e-10);
    const t = 10e-6;
    const left = pulse(x+c*t,0,4,argon).density*(1-bias)/2;
    const right = pulse(x-c*t,0,4,argon).density*(1+bias)/2;
    near(pulse(x,t,4,argon,bias).density,left+right,1e-12);
  }
}
// At 10 µs the two profiles are separated by nearly nine Gaussian widths.
const comparisonTime = 10e-6;
for (const bias of [-1.5,1.5]) {
  const crestOffset = Math.sign(bias) * c * comparisonTime;
  near(pulse(center+crestOffset,comparisonTime,4,argon,bias).density,0.05,1e-12);
  near(pulse(center-crestOffset,comparisonTime,4,argon,bias).density,-0.01,1e-12);
}
for (const ratio of [0,0.5,1,1.5]) {
  const {upstream,downstream} = labSpeeds(c,ratio*c);
  near(upstream,(ratio-1)*c,1e-10);
  near(downstream,(ratio+1)*c,1e-10);
}
console.log('Ion-acoustic continuity, momentum, field signs, sound speed, finite-k limit and probe arrivals, directional pulses and common-flow velocities passed.');

/* Plasma-wave contribution history.
 * 2026-12-04 10:14 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-04 12:37 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-07 09:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */
