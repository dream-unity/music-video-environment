// The recovery stage shares the film's 2904 by 1080 coordinates. Water
// moves immediately, but the opening illustration owns its light and sky.
// Evaluate the trajectory at the recording time, never at a frame count.
function surf(c,t,fade) {
  const {sin,cos,PI}=Math;
  const night=fade(3,4.6,t)*(1-fade(10,14,t));
  const ice=fade(173,180,t)*(1-fade(198,204,t));
  const rise=fade(40,47,t)*(1-fade(78,83,t));
  const foreground=fade(0,.6,t);
  c.lineCap='round';
  // A droplet accelerates over the lip and is lost in the spray. The
  // changing fall line follows the inlet, not a screen translation.
  if (t<22 || (t>49 && t<79) || t>240) {
    const wet=1-fade(16,22,t)+fade(49,56,t)*(1-fade(70,79,t))+fade(240,250,t);
    for (let i=0;i<32;i++) {
      const f=(i*.618034+t*(1.23+.12*sin(i)))%1;
      const x=585+19*cos(i*8.3)+9*sin(i*3.1)+24*f+8*sin(3*f);
      const y=434+21*f+155*f*f;
      c.globalAlpha=foreground*wet*.36*sin(PI*f);
      c.strokeStyle=i%3?'#fff9e9':'#657777';
      c.lineWidth=1.25+(i%3)*.5;
      c.beginPath();
      c.moveTo(x,y);
      c.quadraticCurveTo(x+1.2,y+4+f*5,x+2.3,y+9+f*20);
      c.stroke();
    }
  }
  // Long waves travel farther per period. Fronts splay towards the near
  // shore, with a cross sea and a shorter backwash behind each crest.
  const breeze=t*.21+.8*sin(t*.13);
  const width=1830-940*fade(92,102,t)*(1-fade(152,167,t));
  for (let i=1;i<=68;i++) {
    const u=(i*.754878+t*.074+.026*sin(breeze+i*3))%1;
    const s=sin(i*31.41+2.8*t), swell=sin(i*5.44+1.7*t);
    const x=780+width*((i*.618034)%1)+60*cos(breeze+i*8)+16*swell;
    const y=666+215*u*(.49+.51*u)+3*s+7*swell;
    const a=foreground*(1-.7*ice)*(.22+.08*rise)*sin(PI*u)*(.72+.28*s);
    const length=18+(u+.25)*(53+35*swell);
    c.lineWidth=.9+1.6*u;
    c.globalAlpha=a;
    c.strokeStyle=night>.65?'#062e4b':'#3d625f';
    c.beginPath();
    c.moveTo(x,y);
    c.bezierCurveTo(x+length*.24,y+4*s,x+length*.74,y-5*swell,x+length,y+1.6*s);
    c.stroke();
    if (t>1.2) {
      c.globalAlpha=a*1.7*fade(1.2,3,t);
      c.strokeStyle='#fff9e6';
      c.beginPath();
      c.moveTo(x+3,y-2);
      c.quadraticCurveTo(x+length*.25,y-2+3*s,x+length*.77,y-3-2*swell);
      c.stroke();
    }
  }
}
