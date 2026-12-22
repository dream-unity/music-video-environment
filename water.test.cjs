const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const code = fs.readFileSync(path.join(__dirname, 'water.js'), 'utf8');
const createWater = vm.runInNewContext(code + '\ncreateWater');
const calm = {swell:0, flow:0, glint:0};
const full = {swell:1, flow:1, glint:1};

// Observe the vector drawing commands without needing a browser or a decoded image.
function draw(drawLayer, time, cue=calm) {
  const points = [], paints = [];
  const position = (...p) => points.push(...p);
  const ctx = {
    globalAlpha:.8,
    save(){ this.saved = this.globalAlpha; },
    restore(){ this.globalAlpha = this.saved; },
    beginPath(){},
    moveTo:position, bezierCurveTo:position, quadraticCurveTo:position,
    fill(){ paints.push([this.globalAlpha, this.fillStyle]); }
  };
  drawLayer(ctx, time, cue);
  assert.equal(ctx.globalAlpha, .8);
  return {points, paints};
}

test('the original print is visible at rest and each layer eases in', () => {
  for (const layer of Object.values(createWater())) {
    assert.ok(draw(layer,0).paints.every(([a]) => a === 0));
    assert.ok(draw(layer,1/30).paints.every(([a]) => a >= 0 && a < .025));
    assert.ok(draw(layer,1).paints.some(([a]) => a > .15));
  }
});

test('movement follows song time, independent of playback history', () => {
  for (const layer of Object.values(createWater())) {
    const moment = draw(layer,13.12);
    assert.notDeepEqual(moment,draw(layer,13.2));
    draw(layer,271.7);
    assert.deepEqual(moment,draw(layer,13.12));
  }
});

test('water responds to its own lyric accents only', () => {
  const {sea,falls}=createWater();
  for (const [layer,active] of [[sea,['swell','glint']],[falls,['flow']]]) {
    const baseline=draw(layer,70);
    for (const key of ['swell','flow','glint','flight']) {
      const changed=draw(layer,70,{...calm,[key]:1});
      if (active.includes(key)) assert.notDeepEqual(changed,baseline);
      else assert.deepEqual(changed,baseline);
    }
  }
});

test('bounded work and a clear central seal throughout the recording', () => {
  const {sea,falls}=createWater();
  for(let t=0; t<277; t+=3.17) {
    for(const layer of [sea,falls]) {
      const {points,paints}=draw(layer,t,full);
      assert.ok(paints.length>0 && paints.length<=8);
      assert.ok(paints.every(([a])=>a>=0 && a<=.8));
      for(let i=0; i<points.length; i+=2) {
        const x=points[i], y=points[i+1];
        if(layer===sea) {
          // Strokes at the right edge continue beyond the canvas.
          assert.ok(y>=600 && y<905 && x>540 && (x<1300 || x>1580));
        } else {
          assert.ok(x>=500 && x<880 && y>=430 && y<740);
        }
      }
    }
  }
});
