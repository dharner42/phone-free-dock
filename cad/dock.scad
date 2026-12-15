// =====================================================================
//  Phone-Free Dock  -  iPhone 16 wall mount with Qi2 puck + timer bay
//  Parametric OpenSCAD model.  Units: mm.
//
//  Axes:  X = left/right,  Y = up the wall,  Z = out from the wall.
//  The wall is the Z = 0 plane.  The BODY prints exactly as modelled
//  (back flat on the bed, no supports).  The FACEPLATE prints face-down.
//
//  Export:
//    openscad -D 'part="body"'      -o dock_body.stl      dock.scad
//    openscad -D 'part="faceplate"' -o dock_faceplate.stl dock.scad
//    part="assembly" shows everything (with a ghost phone) for previews.
// =====================================================================

part = "assembly";          // "body" | "faceplate" | "assembly" (preview-only: "faceplate_inplace" "puck" "switch" "phone")
show_phone = true;          // ghost phone in assembly view

$fn = 96;

// ---------------- Charger puck (measure yours and edit) ---------------
puck_d        = 58.3;       // Inland/Micro Center Qi2 15W: 58.3 mm
puck_t        = 7.0;        //                              7.0 mm
puck_clear    = 0.35;       // radial clearance for a snug press fit
cable_w       = 4.5;        // puck cable diameter + clearance
plug_slot     = [18, 13];   // pass-through for the puck's USB plug (X, Z)

// ---------------- Phone ----------------------------------------------
phone         = [71.6, 147.6, 7.8];   // iPhone 16 bare (W, H, T)
case_extra    = 1.6;                  // case wall thickness each side
magsafe_from_bottom = 75;   // MagSafe ring centre above bottom of bare phone
magsafe_bias  = -2;         // puck slightly LOW so magnets pull phone onto switch

// ---------------- Overall body ----------------------------------------
W             = 96;         // overall width
wall          = 2.5;        // general wall thickness
plate_t       = puck_t + 3; // thick upper plate (puck pocket floor = 3 mm)
chin_h        = 36;         // electronics bay height == ledge height
chin_d        = 24;         // bay depth from wall (front opening at Z=chin_d)
corner_r      = 8;

// ---------------- Faceplate -------------------------------------------
face_t        = 3;
lip_h         = 12;         // how far the front lip rises above the ledge
thumb_w       = 36;         // thumb notch in the lip
oled_window   = [25, 13];   // visible window for 0.96" SSD1306
oled_win_cy   = 20;         // window centre height
oled_pcb      = [28.2, 28.2]; // rebate on inner side to locate the PCB
boss_pos      = [[-W/2+6, 6], [W/2-6, 6], [-W/2+6, chin_h-7], [W/2-6, chin_h-7]];
screw_pilot   = 1.8;        // M2 self-tapping pilot hole
screw_clear   = 2.4;

// ---------------- Microswitch (KW11-3Z / SS-5GL size) -----------------
sw_body       = [6.4, 10.2, 20];   // (thickness X, height Y, length Z)
sw_x          = -26;               // mounting face of the rib (switch to +X side)
sw_hole_pitch = 9.5;
sw_slot       = [9, 17];           // lever slot in the ledge (X, Z)
sw_slot_z0    = 7;

// ---------------- Side rails (keep the phone from sliding / falling) --
rail_clear    = 1.5;        // side clearance between case and rail
rail_t        = 3;          // rail wall thickness
rail_h        = 35;         // rail height above the ledge (stays below the side buttons)
rail_return   = 2.5;        // inward lip at the front of each rail

// ---------------- Wall mounting ---------------------------------------
keyhole_head  = 9.5;
keyhole_shank = 4.6;

// ---------------- Derived -------------------------------------------
case_t   = phone[2] + 2*case_extra;
phone_y0 = chin_h + case_extra;                    // bottom of bare phone
puck_cy  = phone_y0 + magsafe_from_bottom + magsafe_bias;
puck_r   = (puck_d + 2*puck_clear) / 2;
cable_x  = 21;                                     // groove x position
rail_in  = (phone[0] + 2*case_extra) / 2 + rail_clear;  // inner face of right rail
top_y    = puck_cy + puck_r + 3;   // plate ends just above the puck (~143 mm: fits a 146 mm bed)
keyhole_xy = [[-39, puck_cy - 5], [39, puck_cy - 5]];   // keyholes beside the puck

// =====================================================================
module rounded_rect(size, r) {
    offset(r) offset(-r) square(size);
}

module outline2d() {
    // back-plate silhouette: square bottom, rounded top
    union() {
        translate([-W/2, 0]) square([W, chin_h]);
        translate([-W/2, chin_h - corner_r*2])
            rounded_rect([W, top_y - chin_h + corner_r*2], corner_r);
    }
}

module keyhole() {
    // narrow slot at the wall face, wider head cavity behind it
    hull() { circle(d = keyhole_head); translate([0, 10]) circle(d = keyhole_head); }
}

module body() {
    difference() {
        union() {
            // full-height back skin
            linear_extrude(wall) outline2d();
            // thick upper plate carrying the puck
            intersection() {
                linear_extrude(plate_t) outline2d();
                translate([-W/2, chin_h, 0]) cube([W, top_y, plate_t]);
            }
            // chin / electronics bay shell (open at the front)
            difference() {
                translate([-W/2, 0, 0]) cube([W, chin_h, chin_d]);
                translate([-W/2 + wall, wall, wall - 0.01])
                    cube([W - 2*wall, chin_h - 2*wall, chin_d]);
            }
            // side rails with a chamfered inward return at the front
            for (sx = [-1, 1]) mirror([sx < 0 ? 1 : 0, 0, 0]) {
                translate([rail_in, chin_h - wall, 0]) cube([rail_t, rail_h + wall, chin_d]);
                hull() {
                    translate([rail_in - 0.01, chin_h, chin_d - 2 - rail_return]) cube([0.01, rail_h, rail_return + 2]);
                    translate([rail_in - rail_return, chin_h, chin_d - 2]) cube([rail_return, rail_h, 2]);
                }
            }
            // screw bosses for the faceplate
            for (p = boss_pos) translate([p[0], p[1], 0]) cylinder(d = 6.5, h = chin_d);
            // vertical rib that holds the microswitch
            translate([sw_x - 2.4, chin_h - wall - 16, 0])
                cube([2.4, 16, chin_d]);
        }

        // ---- puck pocket (open to the front, flush) ----
        translate([0, puck_cy, plate_t - puck_t])
            cylinder(r = puck_r, h = puck_t + 1);
        // ---- cable groove from pocket down into the bay ----
        translate([cable_x - cable_w/2, chin_h - wall - 1, plate_t - cable_w])
            cube([cable_w, puck_cy - chin_h + wall, cable_w + 1]);
        // pass-through hole in the ledge for the puck's plug
        translate([cable_x - plug_slot[0]/2, chin_h - wall - 1, plate_t - cable_w])
            cube([plug_slot[0], wall + 2, plug_slot[1]]);

        // ---- microswitch lever slot in the ledge ----
        translate([sw_x - 0.5, chin_h - wall - 1, sw_slot_z0])
            cube([sw_slot[0], wall + 2, sw_slot[1]]);
        // adjustable mounting slots through the rib (screws along X)
        for (dz = [-sw_hole_pitch/2, sw_hole_pitch/2])
            translate([sw_x - 3, 0, sw_slot_z0 + sw_slot[1]/2 + dz])
                rotate([0, 90, 0])
                    hull() for (y = [chin_h - wall - 12, chin_h - wall - 6])
                        translate([0, y, 0]) cylinder(d = 2.3, h = 4, $fn = 24);

        // ---- faceplate screw pilots ----
        for (p = boss_pos) translate([p[0], p[1], chin_d - 10]) cylinder(d = screw_pilot, h = 11, $fn = 24);

        // ---- USB power cable exit (bottom, against the wall) ----
        translate([W/2 - wall - 30, -1, wall]) cube([16, wall + 2, 8]);
        translate([W/2 - wall - 30, -1, -1]) cube([16, wall + 2, wall + 2]);   // open to wall side so the cable can hug the wall

        // ---- keyholes ----
        for (k = keyhole_xy) translate([k[0], k[1], 0]) {
            // narrow shank slot through the back skin + 2 mm
            translate([0, 0, -1]) linear_extrude(wall + 1)
                hull() { circle(d = keyhole_shank); translate([0, 10]) circle(d = keyhole_shank); }
            // head entry hole through the skin
            translate([0, 0, -1]) cylinder(d = keyhole_head, h = wall + 1);
            // head cavity behind the slot
            translate([0, 0, wall]) linear_extrude(3.5) keyhole();
        }

    }
}

module faceplate() {
    // modelled in place: Z from chin_d to chin_d + face_t
    translate([0, 0, chin_d]) difference() {
        linear_extrude(face_t) difference() {
            translate([-W/2, 0]) offset(1.5) offset(-1.5) square([W, chin_h + lip_h]);
            // thumb notch in the lip
            translate([0, chin_h + lip_h]) scale([1, 0.33]) circle(d = thumb_w);
        }
        // OLED window, chamfered toward the viewer
        translate([0, oled_win_cy, -0.01])
            hull() {
                translate([0, 0, 0]) cube([oled_window[0], oled_window[1], 0.02], center = true);
                translate([0, 0, face_t + 0.03]) cube([oled_window[0] + 3, oled_window[1] + 3, 0.02], center = true);
            }
        // PCB locating rebate on the inner face
        translate([-oled_pcb[0]/2, oled_win_cy - oled_pcb[1]/2 - 3.5, -0.01])
            cube([oled_pcb[0], oled_pcb[1], 1.0]);
        // countersunk screw holes
        for (p = boss_pos) translate([p[0], p[1], -1]) {
            cylinder(d = screw_clear, h = face_t + 2, $fn = 24);
            translate([0, 0, face_t + 1 - 1.3]) cylinder(d1 = screw_clear, d2 = 4.4, h = 1.31, $fn = 24);
        }
    }
}

module ghost_phone() {
    pw = phone[0] + 2*case_extra; ph = phone[1] + 2*case_extra;
    color([0.15, 0.15, 0.18, 0.35])
        translate([-pw/2, chin_h + 0.3, plate_t + 0.3])
            linear_extrude(case_t) rounded_rect([pw, ph], 10);
}

module switch_model() {
    color("dimgray") translate([sw_x, chin_h - wall - sw_body[1] - 0.5, sw_slot_z0 + sw_slot[1]/2 - sw_body[2]/2])
        cube(sw_body);
    color("silver") translate([sw_x + 1.5, chin_h - wall - 1, sw_slot_z0 + 2])
        rotate([-8, 0, 0]) cube([3.4, 0.4 + 3.5, 14]);
}

module puck_model() {
    color([0.85, 0.85, 0.88]) translate([0, puck_cy, plate_t - puck_t + 0.05])
        cylinder(d = puck_d, h = puck_t - 0.1);
}

// =====================================================================
if (part == "body") {
    body();
} else if (part == "faceplate") {
    // print orientation: outer face down
    translate([0, 0, chin_d + face_t]) rotate([180, 0, 0]) faceplate();
} else if (part == "faceplate_inplace") {
    faceplate();
} else if (part == "puck") {
    puck_model();
} else if (part == "switch") {
    switch_model();
} else if (part == "phone") {
    ghost_phone();
} else {
    color([0.95, 0.55, 0.20]) body();
    color([0.25, 0.25, 0.28]) faceplate();
    puck_model();
    switch_model();
    if (show_phone) ghost_phone();
}
