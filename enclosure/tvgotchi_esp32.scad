// TVgotchi enclosure (version 3): shell, plate, lid and key caps. The shell is the one from version 2 (printed). mm.
// Front = -Y, up = +Z. part = "shell", "lid", "plate", "cap" (print 4), "asm" or a "t_*" collision test.
// Plate ("plate"): fills the whole inside of the shell behind the screen board, lies flat on the board's back everywhere
// except around the parts that stick out, replaces the screws (pegs through the board holes), and has 4 legs that reach the lid.
// The lid pushes the plate onto the board when it is closed. No snap parts, no comb, no battery bar.
// Everything marked PROPOSAL is my choice, not a measurement. The plate and the lid are not test printed.
part="plate";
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
module cap(){ ycyl(0,-1.5,0,5.9,2.9); ycyl(0,0.7,0,8,0.7); }

// ---------------- v3 ----------------
lid_in=D-lidT;                          // 68: inside face of the lid
bat=[52,35,7]; bt_y0=lid_in-bat[1];     // battery lies against the lid: y 33..68
py0=5.8;                                // back face of the screen board: post tops 4.2 + board 1.6 (STEP: 4.1 + 1.6, shifted 0.1 like the posts)
plate_t=3;                              // PROPOSAL
fitL=0.05; fitR=0.3; fitB=0.15; fitT=0.15;   // PROPOSAL: air between plate and shell wall. Tight on the left, 0.3 on the right (user: a little margin on one side)
peg_d=2.7; peg_l=1.4;                   // PROPOSAL: board holes are 3.0, board is 1.6 thick, peg ends 0.2 short of the post tops
leg=6; leg_xs=[-48,42]; leg_zs=[4,52];  // 4 legs on the LID, push the plate onto the board
leg_trim=0;                             // PROPOSAL: shorten if the lid does not close
px0=-50+fitL; px1=50-fitR; pz0=wall+fitB; pz1=H-wall-fitT;
// holes in the plate [x0,x1,z0,z1]: parts that stick out behind the board, read from the Waveshare STEP file, +0.6 mm on every side
windows=[
  [-21.0,17.0,29.4,44.6],      // 30 small parts, up to 1.2 high
  [-10.6,-7.6,21.2,23.4],      // one small part
  [18.4,42.6,19.2,45.4],       // largest part, 2.2 high
  [-50,-27.0,19.0,40.2],       // 8-pin connector and its wires, open to the side wall
  [-30.0,22.2,51.8,60],        // 40-pin socket and plug, open to the top
  [-35.0,-32.0,47.5,51.0],     // cable tie slot, PROPOSAL
  [24.0,27.0,47.5,51.0]        // cable tie slot, PROPOSAL
];
module plate_body(){
  difference(){
    union(){
      translate([(px0+px1)/2,py0,0]) body(px1-px0,pz0,pz1-pz0,plate_t,Ri-0.2);
      translate([-8,py0+plate_t-0.01,pz0]) cube([16,(bt_y0-0.5)-(py0+plate_t)+0.01,10.5-pz0]);   // stops the battery 0.5 from its front face
    }
    for(w=windows) translate([w[0],py0-1,w[2]]) cube([w[1]-w[0],plate_t+2,w[3]-w[2]]);
  }
}
module pegs(){ for(p=screws) ycyl(p[0],py0-peg_l,p[1],peg_d,peg_l+0.01); }
module plate(){ plate_body(); pegs(); }

module lid3(){
  difference(){
    union(){
      translate([0,D-lidT,0]) body(W,0,H,lidT,R);
      difference(){                                                              // rim
        translate([0,D-lidT-4,0]) body(W-2*wall-2*gap,wall+gap,H-2*wall-2*gap,4.1,Ri-gap);
        translate([0,D-lidT-5,0]) body(W-2*wall-2*gap-2.4,wall+gap+1.2,H-2*wall-2*gap-2.4,6,0.5);
        translate([-9,D-lidT-5,H-wall-4]) cube([18,6,5]);
      }
      translate([-8,38,57.6]) cube([16,D-lidT-38+0.1,1.1]);                      // hook (as v2 but 0.2 higher: v2 touched the socket wires by 0.12)
      translate([-8,38,58.6]) hull(){ cube([16,2,0.1]); translate([0,0.8,1.2]) cube([16,1,0.1]); }
      // battery against the lid: floor, two rails with lips over the battery edges, open to the front, no bar
      translate([-28.7,bt_y0,wall+gap]) cube([57.4,lid_in-bt_y0+0.1,1.25]);
      for(x=[-28.7,26.3]) translate([x,bt_y0,wall+gap]) cube([2.4,lid_in-bt_y0+0.1,12.0-(wall+gap)]);
      for(x=[-26.3,24.3]) translate([x,bt_y0,10.8]) cube([2.0,lid_in-bt_y0+0.1,1.2]);
      for(x=[-36,29]) translate([x,38,wall+gap]) cube([7,lid_in-38+0.1,6]);      // blocks for the bottom screws
      // ESP32 pocket: back ribs, right end stops (as v2) + a wall above and below the board
      for(x=[esp_x+12,esp_x+26,esp_x+40]) translate([x,esp_y+esp[2]+0.2,esp_z+7]) cube([3,lid_in-(esp_y+esp[2]+0.2)+0.1,14]);
      for(z=[esp_z,esp_z+20]) translate([esp_x+esp[0]+0.5,esp_y-1,z]) cube([3,lid_in-(esp_y-1)+0.1,8]);
      for(z=[esp_z-0.4-1.6,esp_z+esp[1]+0.4]) translate([-49.6,esp_y,z]) cube([49.6+esp_x+esp[0]+3.5,lid_in-esp_y+0.1,1.6]);
      // legs: push the plate onto the screen board
      for(x=leg_xs,z=leg_zs) translate([x,py0+plate_t-0.01,z]) cube([leg,lid_in-(py0+plate_t)+0.11-leg_trim,leg]);
    }
    for(x=[-32.5,32.5]) translate([x,42,0]) cylinder(d=2.1,h=9);
    translate([usb_c[0]-usb_hole[0]/2,D-lidT-1,usb_c[1]-usb_hole[1]/2]) cube([usb_hole[0],lidT+2,usb_hole[1]]);
    for(x=[-9,9]) ycyl(usb_c[0]+x,D-lidT-1,usb_c[1],3.2,lidT+2);                  // connector screws, 18 apart
    for(x=[-30,-22]) translate([x-1.5,D-lidT-1,46]) cube([3,lidT+2,10]);          // vents, moved up so no wall is over them
  }
}

ghosts=[
 ["screen board PCB",      [-36.4,48.7], [2.52,58.52], [4.2,5.8]],
 ["screen glass (in front of the board, STEP)", [-29.3,42.0], [4.72,50.52], [3.0,4.2]],
 ["40-pin socket",         [-29.3,21.6], [52.42,57.52],[2.7,19.2]],
 ["socket plug, hard part",[-29.3,21.6], [52.42,57.52],[19.2,35.8]],
 ["socket wires to first bend",[-29.3,21.6],[52.42,57.52],[35.8,40.8]],
 ["8-pin connector",       [-36.1,-27.6],[19.62,39.52],[5.9,11.5]],
 ["8-pin wires 13 mm",     [-49.4,-36.4],[19.62,39.52],[5.9,11.5]],
 ["ESP32 board 55x28",     [esp_x,esp_x+esp[0]],[esp_z,esp_z+esp[1]],[esp_y,esp_y+esp[2]]],
 ["ESP32 parts+wires 30 to first bend",[esp_x,esp_x+esp[0]],[esp_z,esp_z+esp[1]+2],[esp_y-30,esp_y]],
 ["USB cable straight 45",  [esp_x+esp[0],50],[esp_z+12,esp_z+16],[esp_y-4,esp_y]],
 ["battery 52x35x7 against the lid", [-26,26],[3.5,10.5],[bt_y0,lid_in]],
 ["panel connector body 25x10x20",[22,47],[41,51],[lid_in-20,lid_in]]
];
module gbox(i){ g=ghosts[i]; translate([g[1][0],g[3][0],g[2][0]]) cube([g[1][1]-g[1][0],g[3][1]-g[3][0],g[2][1]-g[2][0]]); }
module allghosts(){ for(i=[0:len(ghosts)-1]) gbox(i); }
gi=0;

if(part=="plate") translate([0,0,-pz0]) plate();                 // stands on its bottom edge, the block lies on the bed
if(part=="lid") translate([0,0,D]) rotate([-90,0,0]) lid3();
if(part=="shell") rotate([90,0,0]) shell_final();
if(part=="cap") translate([0,0,1.4]) rotate([-90,0,0]) cap();
if(part=="asm"){ color([0.93,0.93,0.91,0.35]) { shell_final(); lid3(); } color([0.6,0.4,0.85]) plate(); }
if(part=="layout"){ color([0.93,0.93,0.91,0.2]){ shell_final(); lid3(); } color([0.6,0.4,0.85]) plate();
  for(i=[0:len(ghosts)-1]) color([0.2+0.07*i,0.5,0.9-0.06*i,0.5]) gbox(i); }
if(part=="t_plate_ghost")  intersection(){ plate_body(); allghosts(); }
if(part=="t_pegs_shell")   intersection(){ pegs(); shell_final(); }
if(part=="t_plate_shell")  intersection(){ plate(); shell_final(); }
if(part=="t_plate_lid")    intersection(){ plate(); lid3(); }
if(part=="t_lid_shell")    intersection(){ lid3(); shell_final(); }
if(part=="t_lid_ghost")    intersection(){ lid3(); allghosts(); }
if(part=="t_sweep") intersection(){ translate([(px0+px1)/2,py0,0]) body(px1-px0,pz0,pz1-pz0,lid_in-py0,Ri-0.2); shell_final(); }
if(part=="m_shell") shell_final();
if(part=="m_lid") lid3();
if(part=="m_plate") plate();
if(part=="m_caps") for(z=keys) translate([keyx,0,z]) cap();
