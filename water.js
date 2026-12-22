// Coordinates follow the 2904 × 1080 copperplate. The image itself stays still.
function createWater(image) {
  const {sin, cos, sqrt, PI, min, max} = Math;
  const tau = PI * 2;
  const foam = '#fff6dc', umber = '#70543a';
  // Stable brush positions. No state accumulates between frames or across seeks.
  let seed = 1250;
  function unit() {
    seed = (Math.imul(1664525, seed) + 1013904223) >>> 0;
    return seed / 4294967296;
  }
  function ease(x) {
    x = max(0, min(1, x));
    return x*x*(3 - 2*x);
  }
  function cycle(n) {
    return n - Math.floor(n);
  }
  // A tapered horizontal cut, darker on the underside of a wave.
  function cut(ctx, x, y, w, h, rise) {
    ctx.moveTo(x-w, y);
    ctx.bezierCurveTo(x-w*.35, y-h+rise, x+w*.35, y-h-rise, x+w, y);
    ctx.bezierCurveTo(x+w*.35, y+h*.55-rise, x-w*.35, y+h*.55+rise, x-w, y);
  }

  const ripples = [];
  function inlet(n, left, right, far, near) {
    for (let i=0; i<n; i++) {
      const x = left + (right-left)*unit();
      const y = far + (near-far)*unit();
      const d = (y-600)/300;
      const radius = (8+26*unit())*(.59+d);
      // Let the horizon, cliffs, seal, beach and fading edge of the print show through.
      const bank = x < 1500 ? min(766, 785 - max(0, x-940)*.125) : 895;
      const edge = ease((bank-y)/42)*ease((y-far)/15);
      const depth = 200*Math.log((y-470)/170);
      const long = (x*.19+depth*6)*.017;
      const short = (x*.61-depth*3.7)*.045;
      ripples.push({x, y, radius, edge, d, long, short, a:unit()*tau, b:unit()*tau});
    }
  }
  inlet(115, 621, 1235, 678, 767);
  inlet(45, 576, 944, 720, 765);
  inlet(312, 1800, 2904, 636, 894);
  inlet(49, 1645, 1870, 703, 802);

  const lace = Array.from({length:32}, (_,i) => ({
    x: 578 + i*10.2, r: 4+8*unit(), a: unit()*tau, dy: unit()*5
  }));
  function sea(ctx, t, cue) {
    ctx.save();
    const alpha = ctx.globalAlpha*ease(t/.38);
    const wind = .9 + .25*cue.swell;
    // Gravity-wave dispersion at the scale of the engraving, w² = g k.
    const lowTime = t*sqrt(130*.017), highTime = t*sqrt(130*.045);
    // Two oblique wave trains cross each other. The vertical excursion of
    // their apparent surface grows nearer the eye. The crests break into
    // short engraved strokes rather than displacing any part of the plate.
    for (const p of ripples) {
      const u = p.long - lowTime;
      const v = p.short + highTime;
      const swell = sin(u);
      const x = p.x + wind*(.48+p.d)*(6*cos(u) + 3*sin(v) + 3*cos(t*1.51+p.a));
      const y = p.y + wind*(.45+p.d)*(2*swell + .8*cos(v) + .35*sin(t*1.73+p.b));
      p.px=x;
      p.py=y;
      p.width = p.radius*(.84 + .17*sin(p.a+v) + .12*cos(p.b+u));
      p.rise = .86*sin(p.b+v) + .47*swell;
      p.height = p.edge*(1.06+p.d)*wind*(1+.3*cos(u+p.b)+.25*sin(v+p.a)+.15*swell);
    }
    // Two batches keep the number of paint operations constant.
    ctx.beginPath();
    for (const p of ripples) cut(ctx,p.px,p.py+1.8,p.width*.94,p.height,p.rise);
    ctx.fillStyle=umber;
    ctx.globalAlpha=alpha*.145;
    ctx.fill();
    ctx.beginPath();
    for (const p of ripples) cut(ctx,p.px,p.py,p.width,p.height*.94,p.rise);
    ctx.fillStyle=foam;
    ctx.globalAlpha=alpha*(.29+.10*cue.glint);
    ctx.fill();

    // Shallow wash sweeps toward the printed diagonal of the near beach.
    for (let i=0;i<2;i++) {
      const a = cycle(t/7.8 + i*.5 + .23);
      const pulse = sin(a*PI);
      ctx.beginPath();
      for (const p of lace) {
        const front = .177*(p.x-620) + 722 + 26*a;
        const x = p.x + 6*sin(t*.77+p.a*.25) - 18*a;
        const y = front + 1.4*sin(p.x*.057-t*1.26) + p.dy;
        cut(ctx,x,y,p.r*(.92+.2*cos(p.a+t*2.4)),1.75+.52*sin(t*3+p.a),-1);
        cut(ctx,x+3,y+2.3,p.r*.57,.8,-.58);
      }
      ctx.globalAlpha = alpha*(.42+.12*cue.swell)*pulse*pulse;
      ctx.fill();
    }
    ctx.restore();
  }

  const threads = Array.from({length:68}, () => ({
    u:unit(), offset:unit(), speed:.63+unit()*.18, length:.044+.13*unit(), width:.54+unit()*1.25
  }));
  const spray = Array.from({length:55}, () => ({
    x:603+unit()*61, vx:(unit()-.5)*76, offset:unit(), speed:.63+unit()*.55, apex:5+unit()*17
  }));
  function falls(ctx, t, cue) {
    ctx.save();
    const alpha = ctx.globalAlpha*ease(t/.38);
    const flow = .92+.28*cue.flow;
    // Streamlets spill over the lip with horizontal momentum. Free fall
    // lengthens each thread as it enters the mist at the foot of the cliff.
    for (let ink=0;ink<2;ink++) {
      ctx.beginPath();
      for (let i=ink;i<threads.length;i+=2) {
        const p=threads[i], a=cycle(t*p.speed+p.offset);
        const x=599+29*p.u, vx=10+24*p.u;
        const width=p.width*ease(a*7)*ease((1-a)*6);
        const l=a*(1-p.length), r=l+p.length;
        const x0=x+vx*l, x1=x+vx*r;
        const y0=464+3*p.u + 12*l + 171*l*l;
        const y1=464+3*p.u + 12*r + 171*r*r;
        const mid=(x0+x1)*.5;
        const y=464+3*p.u + 6*(l+r) + 171*l*r;
        ctx.moveTo(x0,y0);
        ctx.quadraticCurveTo(mid-width,y,x1,y1);
        ctx.quadraticCurveTo(mid+width,y,x0,y0);
      }
      ctx.fillStyle=ink?foam:umber;
      ctx.globalAlpha=alpha*flow*(ink ? .55 : .155);
      ctx.fill();
    }

    // Spindrift rises from the pool and falls back into it.
    ctx.beginPath();
    for (const p of spray) {
      const a=cycle(t*p.speed+p.offset);
      const y=665 - 4*flow*p.apex*a*(1-a);
      const x=p.x+p.vx*a, r=sin(a*PI);
      cut(ctx,x,y,2.4*r,1.8*r,r*(a-.5));
    }
    ctx.globalAlpha=alpha*flow*.53;
    ctx.fill();

    // Outward rings at water level disperse into the existing highlights.
    for(let i=0;i<4;i++) {
      const a=cycle(t*.29+i*.25);
      const width=28+92*a;
      ctx.beginPath();
      cut(ctx,635,666+20*a,width,2.35-a,-.3);
      cut(ctx,637+width*.55,669+20*a,width*.55,1.3-a,.5);
      ctx.globalAlpha=alpha*flow*.44*sin(PI*a);
      ctx.fill();
    }
    ctx.restore();
  }
  return {sea,falls};
}
