// TVgotchi enclosure for Raspberry Pi 4 + Waveshare 2.7in e-Paper HAT, mm. Front = -Y, up = +Z.
// Set part to "shell", "lid", "bar", "asm" or "view".
part="shell";
sw_body=4.0;                   // height of the switch body without plunger: MEASURE yours
bar_t=4; bar_top=84-sw_body;   // button support bar
pi_back=31.9;                  // back face of the Pi board (depends on the booster header)
W=104; H=86; D=44; R=8; wall=2; front=3; legH=22; lidT=2; gap=0.25;
zc=43.5;                       // centre of the visible screen (from HAT 3D model)
bx0=-39.56; bx1=45.47;         // board left/right edge
bz0=zc-25.13; bz1=zc+30.9;     // board bottom/top edge
$fn=64;
module body(w,d,h,r){ hull() for(x=[-w/2+r,w/2-r], z=[r,h-r]) translate([x,0,z]) rotate([-90,0,0]) cylinder(r=r,h=d); }
module shell(){
  difference(){
    body(W,D-lidT,H,R);
    translate([0,front,wall]) body(W-2*wall,D,H-2*wall,R-wall);
    translate([-29,-1,zc-19.5]) cube([58,front+2,39]);                        // screen
    for(k=[-19.41,-6.01,7.39,20.79]) translate([39.5,0.8,zc+k-0.5]) cube([4.8,front-0.7,7.1]); // HAT keys
    translate([-34,front-0.8,zc+24]) cube([54,0.9,8]);                        // header pin tips
    for(x=[-20,20]) translate([x,D/2,H-wall-1]) cylinder(d=7.6,h=wall+2);      // buttons
    translate([-35.4,16,-1]) cube([14,18,wall+2]);                            // straight USB-C plug
    for(x=[-12:8:28]) translate([x-1.5,12,-1]) cube([3,24,wall+2]);           // bottom air intake
    translate([-7,D-lidT-1.5,-1]) cube([14,3,wall+1]);                        // lid notch
  }
  for(sx=[-1,1]) translate([sx*39-2.5,0,-legH]) cube([5,D-lidT,legH+0.5]);    // legs
  for(x=[-20,20]) translate([x,D/2,H-wall-3]) difference(){                   // switch frames
    translate([-7.4,-7.4,0]) cube([14.8,14.8,3.2]);
    translate([-6.2,-6.2,-1]) cube([12.4,12.4,6]);
    translate([-8,-3,-1]) cube([16,6,6]);
  }
  for(l=[[-50.2,9.2],[46,4.2]]) translate([l[0],front-0.1,bar_top-bar_t-2]) cube([l[1],D-lidT-4-front,2]); // bar ledges, wider on the left
  xi=W/2-wall+0.1; g=front-0.1;                                               // board guides
  translate([-xi,g,bz0-1.4]) cube([xi+bx0-0.4,5,bz1-bz0+2]);
  translate([bx1+0.4,g,bz0-1.4]) cube([xi-bx1-0.4,5,bz1-bz0+2]);
  for(x=[-xi,34]){
    translate([x,g,bz0-1.4]) cube([xi-34,5,1.1]);
    translate([x,g,bz1+0.3]) cube([xi-34,5,1.4]);
  }
}
module bar(){                                                                 // holds both buttons up
  difference(){
    translate([-49.4,13,bar_top-bar_t]) cube([98.8,D-lidT-4-0.2-13,bar_t]);
    for(x=[-20,20], sx=[-1,1]) translate([x+sx*6.65-1.85,12,bar_top-bar_t-1]) cube([3.7,D/2+4-12,bar_t+2]); // open notches for legs and wires
  }
}
module lid(){
  for(x=[-36.05,21.95], z=[21.9,70.9])                                        // pegs on the Pi mounting holes
    translate([x,pi_back+0.2,z]) rotate([-90,0,0]) cylinder(d=5.5,h=D-lidT-pi_back-0.1);
  difference(){
    translate([0,D-lidT,0]) body(W,lidT,H,R);
    for(x=[-44,-24,-16,-8,0,8,16,32,40]) translate([x-1.5,D-lidT-1,30]) cube([3,lidT+2,36]);     // air vents
    for(x=[-44,-24,-16,-8,0,8,16,32,40]) translate([x-1.5,D-lidT-1,74]) cube([3,lidT+2,6]);      // top air outlet
  }
  difference(){
    translate([0,D-lidT-4,wall+gap]) body(W-2*wall-2*gap,4.1,H-2*wall-2*gap,R-wall-gap);
    translate([0,D-lidT-5,wall+gap+1.2]) body(W-2*wall-2*gap-2.4,6,H-2*wall-2*gap-2.4,R-wall-gap-1.2);
  }
}
if(part=="shell") rotate([90,0,0]) shell();
if(part=="lid") translate([0,0,D]) rotate([-90,0,0]) lid();
if(part=="bar") translate([0,0,-(bar_top-bar_t)]) bar();
if(part=="asm") shell();
if(part=="view"){
  color([0.93,0.93,0.91]){ shell(); lid(); }
  color([0.1,0.1,0.1]) for(x=[-20,20]) translate([x,D/2,H-wall]) cylinder(d=7,h=5);
  color([0.62,0.65,0.6]) translate([-29,3,zc-19.5]) cube([58,0.3,39]);
}
