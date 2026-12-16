// TVgotchi enclosure, ESP32 version: Waveshare 2.7in e-Paper HAT + ESP32 DevKit LiPo + LiPo battery. mm.
// Front = -Y, up = +Z. Set part to "shell", "lid", "cap" (print 4), "asm" or "view".
// Cable comb ("comb"): holds the plugs in the screen socket. Battery bar ("bar"): keeps the battery down.
// Key support ("rest"): keeps the screen board from bending when a key is pressed.
// The vents on the back are the space dog.
// V2 TEST PRINT (nothing published). 70 deep, 100 wide inside. No holder for the ESP32 board: it lies free in the space. Panel connector hole 12x8 is a GUESS. Not test printed. MEASURE the items marked so when the parts arrive.
part="shell";
W=104; H=61; D=70; R=5; Ri=1.5; wall=2; front=3; lidT=2; gap=0.25;
sx=-2.955+6.2; sz=-15.87;          // screen board position (moves the HAT 3D model into the case)
zc=43.5+sz;                    // centre of the visible screen
keys=[for(k=[-19.41,-6.01,7.39,20.79]) zc+k+3.05];  keyx=41.85+sx;
screws=[[-36.05+sx,22.09+sz],[-36.05+sx,70.88+sz],[21.96+sx,70.88+sz]];  // only 3 holes are free
usb_hole=[12,8];               // panel micro-USB opening: MEASURE
usb_c=[34.5,46];                // its centre on the back
esp=[55,28,1.6];               // ESP32 board: MEASURE
esp_x=-49.75; esp_z=14.5; esp_y=D-lidT-15-1.6;   // 15 mm from the board to the first bend on the battery side (user measured). Board is NOT fixed, it lies free
plug_y=35.7;                   // back end of the wire plugs (19.3 socket face + 14 plug): MEASURE
comb_x=[-37+6.2,17+6.2];               // cable comb ends, outside the 20 socket columns
col0=-34.0+6.2; pitch=2.54;        // first socket column
rest_x=36.6+6.2; rest_w=4.6; rest_y=5.9;   // support behind the keys, just behind the screen board
dog_s=1; dog_y=35.5; dog_z=H/2;   // the space dog is now cut through the LEFT side wall of the shell (it is an air vent, no support is near it)   // largest free circle on the lid back (radius 14.9 mm, found from the holder positions), dog scaled so that at least 4 mm of lid is left to every support and hole; lines stay 1.8 mm thick                      // centre of the dog vents on the back
$fn=48;
module body(w,z0,h,d,r){ hull() for(x=[-w/2+r,w/2-r], z=[z0+r,z0+h-r]) translate([x,0,z]) rotate([-90,0,0]) cylinder(r=r,h=d); }
module ycyl(x,y,z,d,h){ translate([x,y,z]) rotate([-90,0,0]) cylinder(d=d,h=h); }

module shell(){
  difference(){
    body(W,0,H,D-lidT,R);
    translate([0,front,0]) body(W-2*wall,wall,H-2*wall,D,Ri);
    translate([-29+sx,-1,zc-19.5]) cube([58,front+2,39]);                        // screen
    translate([-W/2-1,dog_y,dog_z]) rotate([90,0,90]) linear_extrude(wall+2) scale([-1,1]) dog2d();   // the dog, seen from the left side
    for(z=keys){ ycyl(keyx,-1,z,6.4,front+2); ycyl(keyx,0.6,z,8.4,front); }      // key caps
    translate([-34+sx,front-0.8,zc+24]) cube([54,0.9,8]);                        // header pin tips
    for(x=[-32.5,32.5]) translate([x,42,-1]){ cylinder(d=2.8,h=wall+2);          // 2 screws from below
      cylinder(d1=6.4,d2=2.8,h=2.6); }
    translate([-9,37,H-wall-0.01]) cube([18,3.2,1.2]);                           // catch for the lid hook
    for(x=[comb_x[0],comb_x[1]-3]) translate([x-0.15,plug_y-0.15,H-wall-0.01]) cube([3.3,2.3,1.2]);  // cable comb
    for(z=[wall-0.8,H-wall-0.01]) translate([rest_x-0.15,15.8,z]) cube([rest_w+0.3,2.4,0.81]);          // key support
  }
  difference(){                                                                  // screw posts for the screen board
    for(p=screws) ycyl(p[0],front-0.1,p[1],5.5,1.3);   // 1.3: glass sticks out 1.2 in front of the board
    screwholes();
  }
}
module screwholes(){ for(p=screws) ycyl(p[0],1.2,p[1],2.1,4); }
module shell_final(){ difference(){ shell(); screwholes(); } }

module stroke(p){ for(i=[0:len(p)-2]) hull(){ translate(p[i]) circle(d=1.8/dog_s); translate(p[i+1]) circle(d=1.8/dog_s); } }
module dog2d(){                                  // the space dog in a helmet, seen from the back: round helmet, floppy ears, face
  stroke([for(i=[0:40]) let(a=30+300*i/40) 16*[cos(a),sin(a)]]);                       // helmet ring, open at the lower right for the "visor"
  for(m=[0,1]) mirror([m,0]){
    stroke([for(i=[0:10]) let(t=i/10) [7+5*sin(180*t), 8-14*t*(1-0.25*t)]]);          // floppy ear, one smooth curve
    translate([4.2,2.5]) circle(r=1.5);                                                // eye
  }
  translate([0,-2.5]) scale([1,0.75]) circle(r=2.4);                                   // nose
  stroke([[0,-4.8],[0,-6.2]]);                                                         // line down from the nose
  stroke([for(i=[0:8]) let(a=200+140*i/8) [0,-6.2]+3.6*[cos(a),sin(a)]]);             // smiling mouth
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
      translate([-27.5,7.4,wall+gap]) cube([55,D-lidT-7.4+0.1,1.25]);          // battery tray
      for(x=[-27.5,26.3]) translate([x,7.4,wall+gap]) cube([1.2,D-lidT-7.4+0.1,2.75]);
      translate([-10,7.4,wall+gap]) cube([20,0.9,3.25]);                         // battery front stop
      for(x=[-28.7,26.3]) difference(){                                            // walls that carry the battery bar
        translate([x,22,wall+gap]) cube([2.4,D-lidT-22+0.1,13.9-wall-gap]);
        translate([x-1,21,11.8]) cube([4.4,4,1.3]);
      }
      for(x=[-36,29]) translate([x,38,wall+gap]) cube([7,D-lidT-38+0.1,6]);      // blocks for the bottom screws
      // holders for the ESP32 board (board is not fixed, it lies between these): 3 ribs under the back of the board + 2 end stops at the USB end
      for(x=[esp_x+12,esp_x+26,esp_x+40]) translate([x,esp_y+esp[2]+0.2,esp_z+7]) cube([3,D-lidT-(esp_y+esp[2]+0.2)+0.1,14]);   // back ribs, 0.2 mm from the board
      for(z=[esp_z,esp_z+20]) translate([esp_x+esp[0]+0.5,esp_y-1,z]) cube([3,D-lidT-(esp_y-1)+0.1,8]);                          // right end, leaves the USB plug free (z 23..34)
    }
    for(x=[-32.5,32.5]) translate([x,42,0]) cylinder(d=2.1,h=9);
    translate([usb_c[0]-usb_hole[0]/2,D-lidT-1,usb_c[1]-usb_hole[1]/2]) cube([usb_hole[0],lidT+2,usb_hole[1]]);
    for(x=[-9,9]) ycyl(usb_c[0]+x,D-lidT-1,usb_c[1],3.2,lidT+2);                  // connector screws, 18 apart
    for(x=[-30,-22]) translate([x-1.5,D-lidT-1,44]) cube([3,lidT+2,10]);    // vents
    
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
  translate([-28.5,22.1,11.85]) cube([57,2.8,1.2]);
}
module rest(){                                   // push in from the back until the two tongues click
  translate([rest_x,rest_y,wall+0.15]) cube([rest_w,3,H-2*wall-0.3]);
  for(top=[0,1]) translate([0,0,top ? H : 0]) mirror([0,0,top]){
    translate([rest_x,rest_y+2.9,wall+0.15]) cube([rest_w,10.3,1.2]);                  // springy tongue
    translate([rest_x,0,0]) rotate([90,0,90]) linear_extrude(rest_w)                    // nose that clicks in
      polygon([[16.1,wall+0.2],[16.1,wall-0.6],[17.3,wall-0.6],[18.6,wall+0.2]]);
  }
}
module holder_foot(){                           // the lid plate is kept solid 0.6 mm around every holder (no vent or dog line under a support)
  for(x=[esp_x+12,esp_x+26,esp_x+40]) translate([x-0.6,lid_in-1,esp_z+7-0.6]) cube([4.2,lidT+4,15.2]);
  for(z=[esp_z,esp_z+20]) translate([esp_x+esp[0]+0.5-0.6,lid_in-1,z-0.6]) cube([4.2,lidT+4,9.2]);
}
module cap(){ ycyl(0,-1.5,0,5.9,2.9); ycyl(0,0.7,0,8,0.7); }

// ---- layout check volumes: [name, [x0,x1], [z0,z1], [y0,y1]] in case coordinates (front = y 0) ----
// screen board numbers come from the Waveshare STEP file, mapped with the three screw holes: x=3.2-ylocal, z=xlocal+27.62, y=3.9-zlocal
lid_in=D-lidT;
ghosts=[
 ["screen board PCB",      [-36.4,48.7], [2.52,58.52], [4.2,5.8]],
 ["screen glass",          [-29.3,42.0], [4.72,50.52], [3.0,6.8]],
 ["40-pin socket",         [-29.3,21.6], [52.42,57.52],[2.7,19.2]],
 ["socket plug, hard part",[-29.3,21.6], [52.42,57.52],[19.2,35.8]],
 ["socket wires to first bend",[-29.3,21.6],[52.42,57.52],[35.8,40.8]],
 ["8-pin connector",       [-36.1,-27.6],[19.62,39.52],[5.9,11.5]],
 ["8-pin wires 13 mm",     [-49.4,-36.4],[19.62,39.52],[5.9,11.5]],
 ["ESP32 board 55x28",     [esp_x,esp_x+esp[0]],[esp_z,esp_z+esp[1]],[esp_y,esp_y+esp[2]]],
 ["ESP32 parts+wires 30 to first bend",[esp_x,esp_x+esp[0]],[esp_z,esp_z+esp[1]+2],[esp_y-30,esp_y]],
 ["USB cable straight 45",  [esp_x+esp[0],50],[esp_z+12,esp_z+16],[esp_y-4,esp_y]],
 ["battery 52x35x7",       [-26,26],[3.5,10.5],[8.3,43.3]],
 ["panel connector body 25x10x20",[22,47],[41,51],[lid_in-20,lid_in]]
];
module gbox(i){ g=ghosts[i]; translate([g[1][0],g[3][0],g[2][0]]) cube([g[1][1]-g[1][0],g[3][1]-g[3][0],g[2][1]-g[2][0]]); }
gi=0;
if(part=="test") intersection(){ gbox(gi); union(){ shell_final(); lid(); } }
if(part=="layout"){
  color([0.93,0.93,0.91,0.25]){ shell_final(); lid(); }
  for(i=[0:len(ghosts)-1]) color([0.2+0.07*i,0.5,0.9-0.06*i,0.6]) gbox(i);
}

if(part=="dogview") dog2d();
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
