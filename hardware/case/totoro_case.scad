// Digital Pet Totoro, Rev A case: front shell, back shell, battery door and
// four button caps, printed in PETG or PLA with a 0.4 mm nozzle.
//
//   openscad -D 'part="front"' -o front.stl totoro_case.scad
//   parts: front, back, door, caps, assembly (preview only)
//
// Coordinates follow the board: x to the right and y down from the board's
// top-left corner as seen from the screen side, z up towards the screen with
// z = 0 on the board's component (front) face.

part = "assembly";
$fn = 48;

// --- Board (hardware/tools/gen_pcb.py) --------------------------------------
BOARD_W = 44;  BOARD_H = 68;  BOARD_T = 1.0;  BOARD_R = 3;
BOARD_HOLES = [[3, 65], [41, 65]];          // M2, bottom corners
// PTS645: LEFT | MODE | HOME | RIGHT — gentle arc along bottom edge
// Gentle arc: outer buttons sit slightly lower (larger y) than the centre pair.
BUTTONS = [[6.0, 58.6], [16.2, 57.8], [28.5, 57.8], [39.5, 58.6]];
BUTTON_TOP = 4.3;                           // actuator top above the board
USB = [22, 1.63];                           // x centre, z centre of the socket
HOLDER = [2.875, 1.0, 41.125, 54.4];        // Keystone 2479 footprint on the back
HOLDER_H = 13.5;                            // holder + cells; verify on the part

// --- Screen: ER-TFT020-3 with ER-TPC020-3 touch panel -----------------------
SCREEN = [4.5, 1.0, 35, 49];                // x, y, w, h on the board
SCREEN_GAP = 3.5;                           // board front face to screen back
SCREEN_T = 3.62;
VIEW = [31.6, 42.2];                        // window, verify against the panel
VIEW_TOP = 2.2;                             // window top below the screen top

// --- Speaker: 1511 micro speaker (15 x 11 x 3.5 mm) -------------------------
SPK = [15, 11, 3.5];
SPK_POS = [18, 56.6];                       // top-left corner, board coordinates

// --- Case --------------------------------------------------------------------
WALL = 1.6;      // side walls
PLATE = 1.2;     // front and back plates
FIT = 0.4;       // board to wall clearance
LIP_H = 1.6;     // the inner half of the front wall continues down into the back shell
TOL = 0.2;       // clearance between mating printed parts
E = 0.01;        // overlap so touching solids fuse
// Tamagotchi-style: rounder outer silhouette and soft vertical edges (not a sharp box).
OUT_R = 9;
SHELL_EDGE_R = 1.6;

Z_FRONT = SCREEN_GAP + SCREEN_T + PLATE;     // outer front face
Z_SPLIT = -BOARD_T;                          // shells meet at the board's back
Z_BACK = -BOARD_T - HOLDER_H - PLATE;        // outer back face
OUT = [-FIT - WALL, -FIT - WALL, BOARD_W + FIT + WALL, BOARD_H + FIT + WALL];
INNER = [-FIT, -FIT, BOARD_W + FIT, BOARD_H + FIT];

DOOR_SCREW = [10, 57.2];
DOOR = [2.4, 0.6, 41.6, 55.0];               // opening over the battery holder

// Board y runs down; OpenSCAD y runs up.
function fy(y) = BOARD_H - y;

module rrect(x0, y0, x1, y1, r) {
    hull() for (x = [x0 + r, x1 - r], y = [y0 + r, y1 - r])
        translate([x, fy(y), 0]) circle(r = r);
}

module outer2d() { rrect(OUT[0], OUT[1], OUT[2], OUT[3], OUT_R); }
module inner2d() { rrect(INNER[0], INNER[1], INNER[2], INNER[3], BOARD_R + FIT); }
module lip2d(grow = 0) {
    difference() {
        offset(delta = WALL / 2 + grow) inner2d();
        inner2d();
    }
}

module rounded_slab(shape2d, z0, height, edge_r = SHELL_EDGE_R) {
    if (edge_r > 0 && height > 2 * edge_r)
        translate([0, 0, z0 + edge_r])
            minkowski() {
                linear_extrude(height - 2 * edge_r) shape2d();
                sphere(r = edge_r, $fn = 20);
            }
    else
        translate([0, 0, z0]) linear_extrude(height) shape2d();
}

module at(p, z = 0) { translate([p[0], fy(p[1]), z]) children(); }

// --- Front shell --------------------------------------------------------------
module front_shell() {
    plate_in = Z_FRONT - PLATE;
    difference() {
        union() {
            // Walls and front plate (rounded outer skin).
            difference() {
                rounded_slab(outer2d(), Z_SPLIT, Z_FRONT - Z_SPLIT);
                translate([0, 0, Z_SPLIT - 1]) linear_extrude(plate_in - Z_SPLIT + 1) inner2d();
            }
            // Lip that keys into the back shell.
            translate([0, 0, Z_SPLIT - LIP_H]) linear_extrude(LIP_H + E) lip2d(-TOL / 2);
            // Board bosses at the bottom holes, for M2 self-tapping screws.
            for (h = BOARD_HOLES) at(h) cylinder(d = 4.5, h = plate_in + E);
            // Board stops at the top corners (no parts there on the front).
            for (x = [0.4, BOARD_W - 2.4]) translate([x, fy(2.4), 0]) cube([2, 2, plate_in + E]);
            // Screen frame: side and top ribs; the bottom stays open for the flex cables.
            screen_frame(plate_in);
            // Button guides.
            for (b = BUTTONS) at(b, BUTTON_TOP + 0.8) difference() {
                cylinder(d = 11.4, h = plate_in - BUTTON_TOP - 0.8 + E);
                translate([0, 0, -1]) cylinder(d = 10.4, h = 10);
            }
        }
        // Screen window with a 45 degree chamfer to the outside.
        at([SCREEN[0] + (SCREEN[2] - VIEW[0]) / 2, SCREEN[1] + VIEW_TOP], plate_in - 0.01)
            hull() {
                translate([0, -VIEW[1], 0]) cube([VIEW[0], VIEW[1], 0.01]);
                translate([-PLATE, -VIEW[1] - PLATE, PLATE + 0.02])
                    cube([VIEW[0] + 2 * PLATE, VIEW[1] + 2 * PLATE, 0.01]);
            }
        // Button holes.
        for (b = BUTTONS) at(b, plate_in - 1) cylinder(d = 7 + 2 * TOL, h = PLATE + 2);
        // Pilot holes in the bosses.
        for (h = BOARD_HOLES) at(h, -1) cylinder(d = 1.6, h = plate_in - 0.6 + 1);
        usb_cut();
    }
}

module screen_frame(plate_in) {
    x0 = SCREEN[0]; y0 = SCREEN[1]; w = SCREEN[2]; h = SCREEN[3];
    rib = 0.8; c = TOL;
    z0 = SCREEN_GAP + 1;   // stays above every part under the screen (USB-C is 3.3 mm)
    translate([0, 0, z0]) linear_extrude(plate_in - z0 + E) difference() {
        rrect(x0 - c - rib, y0 - c - rib, x0 + w + c + rib, y0 + h + c + rib, 0.5);
        rrect(x0 - c, y0 - c, x0 + w + c, y0 + h + c, 0.3);
        rrect(x0 + 4, y0 + h - 1, x0 + w - 4, y0 + h + 2, 0.3);
    }
}

module usb_cut() {
    translate([USB[0], fy(0) + FIT + WALL + 1, USB[1]]) rotate([90, 0, 0])
        linear_extrude(WALL + FIT + 3) hull()
            for (dx = [-(9.6 - 3.8) / 2, (9.6 - 3.8) / 2]) translate([dx, 0]) circle(d = 3.8);
}

// --- Back shell ------------------------------------------------------------------
module back_shell() {
    plate_in = Z_BACK + PLATE;
    difference() {
        union() {
            difference() {
                rounded_slab(outer2d(), Z_BACK, Z_SPLIT - Z_BACK);
                translate([0, 0, plate_in]) linear_extrude(Z_SPLIT - plate_in + 1) inner2d();
            }
            // Screw columns through the board holes into the front bosses.
            for (h = BOARD_HOLES) at(h, plate_in - E) cylinder(d = 5, h = Z_SPLIT - plate_in + E);
            // Door screw column, also a board support.
            at(DOOR_SCREW, plate_in - E) cylinder(d = 4.5, h = Z_SPLIT - plate_in + E);
            // Board supports at the top corners, outside the battery holder.
            for (x = [0, BOARD_W - 2.4]) translate([x, fy(2.4), plate_in - E])
                cube([2.4, 2, Z_SPLIT - plate_in + E]);
            // Speaker pocket walls.
            at([SPK_POS[0] - 0.8 - TOL, SPK_POS[1] + SPK[1] + 0.8 + TOL], plate_in - E) difference() {
                cube([SPK[0] + 1.6 + 2 * TOL, SPK[1] + 1.6 + 2 * TOL, SPK[2] + E]);
                translate([0.8, 0.8, -1]) cube([SPK[0] + 2 * TOL, SPK[1] + 2 * TOL, SPK[2] + 2]);
            }
        }
        // Room for the front shell's lip.
        translate([0, 0, Z_SPLIT - LIP_H - TOL]) linear_extrude(LIP_H + 1) lip2d(TOL / 2);
        // Screw holes with counterbores for M2 pan heads.
        for (h = BOARD_HOLES) {
            at(h, Z_BACK - 1) cylinder(d = 2.4, h = 40);
            at(h, Z_BACK - 1) cylinder(d = 4.2, h = 1 + 2.0);
        }
        at(DOOR_SCREW, Z_BACK + 0.6) cylinder(d = 1.6, h = 40);
        // Battery door opening and the rebate its top hooks slide under.
        translate([0, 0, Z_BACK - 1]) linear_extrude(PLATE + 2) door2d(TOL);
        translate([0, 0, Z_BACK - 1]) linear_extrude(1 + 0.6) door_tab2d(TOL);
        translate([0, 0, plate_in - 0.6]) linear_extrude(0.6 + 0.01)
            rrect(DOOR[0] + 6, DOOR[1] - 0.9 - TOL, DOOR[2] - 6, DOOR[1] + 1, 0.3);
        // Speaker grille.
        for (i = [0:4], j = [0:2])
            at([SPK_POS[0] + 2.1 + i * 2.7, SPK_POS[1] + 2.8 + j * 2.7], Z_BACK - 1)
                cylinder(d = 1.6, h = PLATE + 2, $fn = 16);
    }
}

module door2d(grow = 0) {
    offset(delta = grow) rrect(DOOR[0], DOOR[1], DOOR[2], DOOR[3], 1.5);
}

// The screw tab sits in a recess in the outer half of the back plate.
module door_tab2d(grow = 0) {
    translate([DOOR_SCREW[0], fy(DOOR_SCREW[1])]) circle(d = 6 + 2 * grow);
}

// --- Battery door ------------------------------------------------------------------
module battery_door() {
    difference() {
        union() {
            translate([0, 0, Z_BACK]) linear_extrude(PLATE) door2d();
            translate([0, 0, Z_BACK]) linear_extrude(0.6) door_tab2d();
            // Hook that slides into the slot under the back shell's top edge.
            translate([0, 0, Z_BACK + PLATE - 0.6]) linear_extrude(0.6)
                rrect(DOOR[0] + 6.4, DOOR[1] - 0.9, DOOR[2] - 6.4, DOOR[1] + 0.5, 0.3);
            // Finger grip.
            at([22 - 6, DOOR[3] - 4], Z_BACK - 0.4) cube([12, 1, 0.4]);
        }
        at(DOOR_SCREW, Z_BACK - 1) cylinder(d = 2.4, h = 10);
    }
}

// --- Button caps -------------------------------------------------------------------
module button_cap() {
    stem = 7; flange = 10; travel = 0.3;
    plate_in = Z_FRONT - PLATE;
    flange_h = plate_in - BUTTON_TOP - travel;
    cylinder(d = flange, h = flange_h);
    cylinder(d = stem, h = flange_h + PLATE + 0.8);
}

module caps_print() { for (i = [0:3]) translate([i * 12, 0, 0]) button_cap(); }

// --- Assembly preview --------------------------------------------------------------
module board_dummy() {
    color("darkgreen") translate([0, 0, -BOARD_T]) linear_extrude(BOARD_T)
        rrect(0, 0, BOARD_W, BOARD_H, BOARD_R);
    color("black") at([SCREEN[0], SCREEN[1] + SCREEN[3]], SCREEN_GAP)
        cube([SCREEN[2], SCREEN[3], SCREEN_T]);
    color("dimgray") translate([HOLDER[0], fy(HOLDER[3]), -BOARD_T - HOLDER_H])
        cube([HOLDER[2] - HOLDER[0], HOLDER[3] - HOLDER[1], HOLDER_H]);
    for (b = BUTTONS) color("silver") at(b) translate([-3, -3, 0]) cube([6, 6, 3.5]);
}

if (part == "front") front_shell();
else if (part == "back") back_shell();
else if (part == "door") battery_door();
else if (part == "caps") caps_print();
else if (part == "assembly") {
    board_dummy();
    color("ivory", 0.9) front_shell();
    color("tan", 0.9) back_shell();
    color("peru") battery_door();
    for (b = BUTTONS) color("brown") at(b, BUTTON_TOP) button_cap();
}