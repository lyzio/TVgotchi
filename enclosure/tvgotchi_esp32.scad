// TVgotchi enclosure, ESP32 version: Waveshare 2.7in e-Paper HAT + ESP32 DevKit LiPo + LiPo battery. mm.
// Front = -Y, up = +Z. Set part to "shell", "lid", "cap" (print 4), "asm" or "view".
// Cable comb ("comb"): holds the plugs in the screen socket. Battery bar ("bar"): keeps the battery down.
// Key support ("rest"): keeps the screen board from bending when a key is pressed.
// The vents on the back are the space dog.
// DRAFT: not test printed. MEASURE the items marked so when the parts arrive.
part="shell";
W=90; H=61; D=48; R=5; Ri=1.5; wall=2; front=3; lidT=2; gap=0.25;
sx=-2.955; sz=-15.87;          // screen board position (moves the HAT 3D model into the case)
zc=43.5+sz;                    // centre of the visible screen
keys=[for(k=[-19.41,-6.01,7.39,20.79]) zc+k+3.05];  keyx=41.85+sx;
screws=[[-36.05+sx,22.09+sz],[-36.05+sx,70.88+sz],[21.96+sx,70.88+sz]];  // only 3 holes are free
usb_hole=[12,8];               // panel micro-USB opening: MEASURE
usb_c=[0,46.5];                // its centre on the back
esp=[48,28,1.6];               // ESP32 board: MEASURE
esp_x=-34; esp_z=14; esp_y=39.9;
plug_y=33.4;                   // back end of the wire plugs (19.3 socket face + 14 plug): MEASURE
comb_x=[-37,17];               // cable comb ends, outside the 20 socket columns
col0=-34.0; pitch=2.54;        // first socket column
rest_x=36.6; rest_w=4.6; rest_y=5.9;   // support behind the keys, just behind the screen board
dog_z=23;                      // centre of the dog vents on the back
$fn=48;
module body(w,z0,h,d,r){ hull() for(x=[-w/2+r,w/2-r], z=[z0+r,z0+h-r]) translate([x,0,z]) rotate([-90,0,0]) cylinder(r=r,h=d); }
module ycyl(x,y,z,d,h){ translate([x,y,z]) rotate([-90,0,0]) cylinder(d=d,h=h); }

module shell(){
  difference(){
    body(W,0,H,D-lidT,R);
    translate([0,front,0]) body(W-2*wall,wall,H-2*wall,D,Ri);
    translate([-29+sx,-1,zc-19.5]) cube([58,front+2,39]);                        // screen
    for(z=keys){ ycyl(keyx,-1,z,6.4,front+2); ycyl(keyx,0.6,z,8.4,front); }      // key caps
    translate([-34+sx,front-0.8,zc+24]) cube([54,0.9,8]);                        // header pin tips
    for(x=[-32.5,32.5]) translate([x,42,-1]){ cylinder(d=2.8,h=wall+2);          // 2 screws from below
      cylinder(d1=6.4,d2=2.8,h=2.6); }
    translate([-9,37,H-wall-0.01]) cube([18,3.2,1.2]);                           // catch for the lid hook
    for(x=[comb_x[0],comb_x[1]-3]) translate([x-0.15,plug_y-0.15,H-wall-0.01]) cube([3.3,2.3,1.2]);  // cable comb
    for(z=[wall-0.8,H-wall-0.01]) translate([rest_x-0.15,15.8,z]) cube([rest_w+0.3,2.4,0.81]);          // key support
  }
  difference(){                                                                  // screw posts for the screen board
    for(p=screws) ycyl(p[0],front-0.1,p[1],5.5,1.2);
    screwholes();
  }
}
module screwholes(){ for(p=screws) ycyl(p[0],1.2,p[1],2.1,4); }
module shell_final(){ difference(){ shell(); screwholes(); } }

module stroke(p){ for(i=[0:len(p)-2]) hull(){ translate(p[i]) circle(d=1.6); translate(p[i+1]) circle(d=1.6); } }
module dog2d(){                                  // the space dog in a helmet, seen from the back
  for(a=[[20,70],[110,160],[196,246],[294,344]]) stroke([for(i=[0:12]) let(t=a[0]+(a[1]-a[0])*i/12) 16*[cos(t),sin(t)]]);
  for(m=[0,1]) mirror([m,0]){ stroke([[6,7.5],[9.5,7],[11,2],[9.5,-3],[7.5,-1.5]]);   // ear
    translate([3.8,2]) circle(r=1.3); }                                                // eye
  translate([0,-3]) scale([1,0.7]) circle(r=2);                                        // nose
  stroke([[-4,-6.5],[-2,-8],[0,-6.8],[2,-8],[4,-6.5]]);                               // mouth
}

module lid(){
  difference(){
    union(){
      translate([0,D-lidT,0]) body(W,0,H,lidT,R);
      difference(){                                                              // rim
        translate([0,D-lidT-4,0]) body(W-2*wall-2*gap,wall+gap,H-2*wall-2*gap,4.1,Ri-gap);
        translate([0,D-lidT-5,0]) body(W-2*wall-2*gap-2.4,wall+gap+1.2,H-2*wall-2*gap-2.4,6,0.5);
        translate([-9,D-lidT-5,H-wall-4]) cube([18,6,5]);
      }
      translate([-8,38,57.4]) cube([16,D-lidT-38+0.1,1.3]);                      // hook
      translate([-8,38,58.6]) hull(){ cube([16,2,0.1]); translate([0,0.8,1.2]) cube([16,1,0.1]); }
      translate([-26.8,7.4,wall+gap]) cube([53.6,D-lidT-7.4+0.1,1.25]);          // battery tray
      for(x=[-26.8,25.6]) translate([x,7.4,wall+gap]) cube([1.2,D-lidT-7.4+0.1,2.75]);
      translate([-10,7.4,wall+gap]) cube([20,0.9,3.25]);                         // battery front stop
      for(x=[-28,25.6]) difference(){                                            // walls that carry the battery bar
        translate([x,22,wall+gap]) cube([2.4,D-lidT-22+0.1,13.9-wall-gap]);
        translate([x-1,21,11.8]) cube([4.4,4,1.3]);
      }
      difference(){                                                              // zip tie bridge for the wires
        translate([20,D-lidT-4,24]) cube([4,4+0.1,9]);
        translate([19,D-lidT-2.6,26.5]) cube([6,1.8,4]);
      }
      for(x=[-36,29]) translate([x,38,wall+gap]) cube([7,D-lidT-38+0.1,6]);      // blocks for the bottom screws
      for(end=[0,1]) for(z=[esp_z+3,esp_z+19])                                   // holders for the ESP32 board
        translate([end==0 ? esp_x-2 : esp_x+esp[0]-1, esp_y-1.4, z]) cube([3,D-lidT-esp_y+1.5,6]);
      translate([esp_x-2,esp_y-1.4,esp_z-2]) cube([6,D-lidT-esp_y+1.5,2]);       // board stops
      translate([esp_x+esp[0]-4,esp_y-1.4,esp_z-2]) cube([6,D-lidT-esp_y+1.5,2]);
    }
    translate([esp_x-0.25,esp_y-0.1,esp_z]) cube([esp[0]+0.5,esp[2]+0.2,40]);    // slot, board slides in from above
    for(x=[-32.5,32.5]) translate([x,42,0]) cylinder(d=2.1,h=9);
    translate([usb_c[0]-usb_hole[0]/2,D-lidT-1,usb_c[1]-usb_hole[1]/2]) cube([usb_hole[0],lidT+2,usb_hole[1]]);
    for(x=[-9,9]) ycyl(usb_c[0]+x,D-lidT-1,usb_c[1],3.2,lidT+2);                  // connector screws, 18 apart
    for(x=[-30,-22,22,30]) translate([x-1.5,D-lidT-1,44]) cube([3,lidT+2,10]);    // vents
    translate([0,D+1,dog_z]) rotate([90,0,0]) linear_extrude(lidT+1.01) dog2d();   // only through the back wall
  }
}
module comb(){                                   // push up over the wires until the two tabs click into the ceiling
  difference(){
    translate([comb_x[0],plug_y,51.5]) cube([comb_x[1]-comb_x[0],2,H-wall-51.5-0.2]);
    for(i=[0:19]) translate([col0+i*pitch-0.8,plug_y-1,52.8]) cube([1.6,4,12]);      // one slot per column, open upwards
  }
  for(x=[comb_x[0],comb_x[1]-3]) translate([x,plug_y,H-wall-0.3]){ cube([3,2,1.2]);
    translate([0,0,0.5]) hull(){ translate([0,2,0]) cube([3,0.01,0.7]); translate([0,2.3,0.3]) cube([3,0.01,0.1]); } }
}
module bar(){                                    // slides into the two notches of the battery walls
  translate([-28,22.1,11.85]) cube([56,2.8,1.2]);
}
module rest(){                                   // push in from the back until the two tongues click
  translate([rest_x,rest_y,wall+0.15]) cube([rest_w,3,H-2*wall-0.3]);
  for(top=[0,1]) translate([0,0,top ? H : 0]) mirror([0,0,top]){
    translate([rest_x,rest_y+2.9,wall+0.15]) cube([rest_w,10.3,1.2]);                  // springy tongue
    translate([rest_x,0,0]) rotate([90,0,90]) linear_extrude(rest_w)                    // nose that clicks in
      polygon([[16.1,wall+0.2],[16.1,wall-0.6],[17.3,wall-0.6],[18.6,wall+0.2]]);
  }
}
module cap(){ ycyl(0,-1.5,0,5.9,2.9); ycyl(0,0.7,0,8,0.7); }

if(part=="shell") rotate([90,0,0]) shell_final();
if(part=="lid") translate([0,0,D]) rotate([-90,0,0]) lid();
if(part=="comb") translate([0,0,plug_y+2.3]) rotate([-90,0,0]) comb();
if(part=="combasm") comb();
if(part=="barasm") bar();
if(part=="rest") translate([0,0,rest_x+rest_w]) rotate([0,90,0]) rest();   // lies on its side
if(part=="restasm") rest();
if(part=="bar") translate([0,0,-11.85]) bar();
if(part=="cap") translate([0,0,1.4]) rotate([-90,0,0]) cap();
if(part=="asm") shell_final();
if(part=="lidasm") lid();
if(part=="caps") for(z=keys) translate([keyx,0,z]) cap();
if(part=="view"){
  color([0.93,0.93,0.91]){ shell_final(); lid(); }
  color([0.9,0.6,0.2]){ comb(); bar(); rest(); }
  color([0.12,0.12,0.12]) for(z=keys) translate([keyx,0,z]) cap();
  color([0.62,0.65,0.6]) translate([-29+sx,3,zc-19.5]) cube([58,0.3,39]);
}
