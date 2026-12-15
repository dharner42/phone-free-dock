"""
Phone-Free Dock  -  parametric CAD model (CadQuery)

A compact iPhone 16 wall dock with a flush Qi2 puck, side rails, a front lip,
and a seamless electronics chin (OLED + ESP32 + microswitch), accessed from
a hidden rear cover.

Axes: X = left/right, Y = up the wall, Z = out from the wall (wall is Z = 0).
The body is modelled on the wall (Z = 0) but exported STANDING UP on its
base (print orientation: no supports, the front lip and rails print as
vertical walls). The rear cover prints flat.

    python3 dock.py            # writes out/*.stl, out/*.step

Every dimension below is a parameter: measure your puck / case and edit.
"""
import math
import os

import cadquery as cq
import trimesh

# ---------------------------------------------------------------- charger puck
PUCK_D = 58.6          # ESR HaloLock Qi2 Mini 15 W (58.6 x 6.4 mm, fixed USB-C cable)
PUCK_T = 6.4          # Anker MagGo Qi2 pad instead? use PUCK_D = 60.0, PUCK_T = 12.0
PUCK_CLEAR = 0.3       # radial clearance (snug press fit)
PLUG = (13.0, 7.5)     # slot the cable's USB-C end is threaded through to the back

# ---------------------------------------------------------------------- phone
PHONE_W, PHONE_H, PHONE_T = 71.6, 147.6, 7.8   # iPhone 16, bare
CASE_EXTRA = 2.8                                 # case wall each side (2.8 mm MagSafe case;
                                                 #  measure the sides - if thinner, lower this)
MAGSAFE_FROM_BOTTOM = 75.0  # MagSafe centre above the bare phone's bottom edge
MAGSAFE_BIAS = -2.0         # puck slightly low: magnets pull the phone onto the switch
SIDE_CLEAR = 1.25
FRONT_CLEAR = 1.5

# ----------------------------------------------------------------------- form
PLATE_T = PUCK_T + 3.0      # back plate (pocket floor 3 mm)
WALL = 2.4                  # general wall
FRONT_WALL = 2.2            # chin face (OLED side)
RAIL_T = 3.4
LIP_T = 2.6
CHIN_H = 36.0               # ledge height (electronics bay below)
LIP_H = 12.0                # front lip above the ledge
RAIL_H = 34.0               # side rails above the ledge (below the side buttons)
RAIL_SLOPE = 18.0           # rails drop this much from back to front (wedge profile)
RETURN = 2.0                # inward lip at the front of each rail
R_OUTLINE = 10.0            # corner radius seen from the front
R_EDGE = 3.0                # soft front edges
R_SMALL = 1.0
THUMB_R = 22.0              # thumb scoop in the lip
THUMB_DEPTH = 6.0

# ------------------------------------------------------------------- display
OLED_WIN = (25.0, 13.0)
OLED_WIN_CY = 20.0
OLED_PCB = (28.2, 28.2)     # locating rebate on the inside of the chin face

# ------------------------------------------------------------- microswitch
SW_X = -26.0                # rib face; switch body sits on +X side of it
SW_SLOT = (9.0, 11.0)       # lever slot in the ledge (X, Z)
SW_HOLE_PITCH = 9.5

# ------------------------------------------------------------------ mounting
KEYHOLE_HEAD = 8.2          # fits #6 / M3.5 pan-head screws
KEYHOLE_SHANK = 4.2
COVER_T = 1.6               # rear cover thickness (recessed flush)
FIT = 0.15                  # rear cover clearance per side

# ------------------------------------------------------------------ derived
CASE_W = PHONE_W + 2 * CASE_EXTRA
CASE_T = PHONE_T + 2 * CASE_EXTRA
RAIL_IN = CASE_W / 2 + SIDE_CLEAR                 # inner face of a rail
W = 2 * (RAIL_IN + RAIL_T)                        # overall width
PHONE_FRONT = PLATE_T + CASE_T + FRONT_CLEAR      # front of the phone pocket
D = PHONE_FRONT + LIP_T                           # overall depth
PUCK_R = PUCK_D / 2 + PUCK_CLEAR
PUCK_CY = CHIN_H + CASE_EXTRA + MAGSAFE_FROM_BOTTOM + MAGSAFE_BIAS
TOP_Y = PUCK_CY + PUCK_R + 3.0                    # plate ends just above the puck (keep <= bed height)
RAIL_TOP = CHIN_H + RAIL_H
BAY = (W - 2 * WALL, CHIN_H - 2 * WALL)           # bay opening (X, Y)
KEYHOLE_X = (PUCK_R + W / 2) / 2 + 0.5
SW_ZC = (COVER_T + D - FRONT_WALL) / 2               # switch body centre (fits the 20 mm body in the bay)


FILLET_LIP = os.environ.get('FILLET_LIP', '1') == '1'


def export_stl(wp, path, tol=0.02, ang=0.1):
    """Tessellate and clean the mesh so slicers get a watertight STL."""
    cq.exporters.export(wp, path, tolerance=tol, angularTolerance=ang)
    m = trimesh.load(path)
    m.merge_vertices()
    m.update_faces(m.nondegenerate_faces())
    m.update_faces(m.unique_faces())
    m.remove_unreferenced_vertices()
    m.export(path)  # binary STL
    return m.is_watertight


def box(x0, x1, y0, y1, z0, z1):
    return (cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False)
            .translate((x0, y0, z0)))


def sel_box(x0, x1, y0, y1, z0, z1):
    return cq.selectors.BoxSelector((x0, y0, z0), (x1, y1, z1))


def try_fillet(wp, selector, r, label):
    for rr in (r, r * 0.75, r * 0.5):
        try:
            out = wp.edges(selector).fillet(rr)
            if out.val().isValid():
                if rr != r:
                    print(f"  {label}: fillet reduced to {rr:.2f}")
                return out
        except Exception:
            pass
    print(f"  {label}: fillet skipped")
    return wp


def body():
    # Silhouette from the front: one rounded slab for the plate, one for the chin.
    plate = (cq.Workplane("XY").center(0, TOP_Y / 2).rect(W, TOP_Y)
             .extrude(PLATE_T).edges("|Z").fillet(R_OUTLINE).faces(">Z").edges().fillet(2.0))
    chin = (cq.Workplane("XY").center(0, RAIL_TOP / 2).rect(W, RAIL_TOP)
            .extrude(D).edges("|Z").fillet(R_OUTLINE))
    # Side profile: rails slope down toward the front.
    ang = math.degrees(math.atan2(RAIL_SLOPE, D - PLATE_T))
    slope_cut = (cq.Workplane("XY").box(W + 20, 80, 80, centered=(True, False, False))
                 .translate((0, 0, -40))
                 .rotate((0, 0, 0), (1, 0, 0), ang)
                 .translate((0, RAIL_TOP, PLATE_T)))
    chin = chin.cut(slope_cut)
    b = plate.union(chin)

    # Soft outer edges on everything that faces the room.
    b = try_fillet(b, sel_box(-W, W, -1, TOP_Y + 1, PLATE_T + 0.3, D + 1), R_EDGE, "chin front/slope")

    # Phone pocket, front opening between the rail returns, thumb scoop.
    b = b.cut(box(-RAIL_IN, RAIL_IN, CHIN_H, TOP_Y + 10, PLATE_T, PHONE_FRONT))
    b = b.cut(box(-RAIL_IN + RETURN, RAIL_IN - RETURN, CHIN_H + LIP_H, TOP_Y + 10, PLATE_T + 1, D + 5))
    scoop = (cq.Workplane("XY").circle(THUMB_R).extrude(D)
             .translate((0, CHIN_H + LIP_H + THUMB_R - THUMB_DEPTH, PLATE_T + 1)))
    b = b.cut(scoop)
    if FILLET_LIP:
        b = try_fillet(b, sel_box(-RAIL_IN + RETURN + 0.5, RAIL_IN - RETURN - 0.5, CHIN_H + 1, CHIN_H + LIP_H + 0.3,
                                  PHONE_FRONT - 0.3, D + 1), R_SMALL, "lip top")
    b = try_fillet(b, sel_box(-W, W, CHIN_H - 0.3, CHIN_H + 0.3, PLATE_T - 0.3, PHONE_FRONT + 0.3),
                   1.5, "ledge inside corner")

    # Qi2 puck pocket (flush) with a small lead-in chamfer.
    pocket = (cq.Workplane("XY").circle(PUCK_R).extrude(PUCK_T + 1)
              .translate((0, PUCK_CY, PLATE_T - PUCK_T)))
    b = b.cut(pocket)
    b = try_fillet(b, sel_box(-PUCK_R - 1, PUCK_R + 1, PUCK_CY - PUCK_R - 1, PUCK_CY + PUCK_R + 1,
                              PLATE_T - 0.2, PLATE_T + 0.2), 0.6, "puck pocket edge")

    # Cable: plug slot through the plate at the bottom of the pocket, then a
    # channel on the back (hidden against the wall) down into the bay.
    y_slot = PUCK_CY - PUCK_R
    b = b.cut(box(-PLUG[0] / 2, PLUG[0] / 2, y_slot - PLUG[1] / 2 - 1, y_slot + 4, -1, PLATE_T + 1))
    b = b.cut(box(-PLUG[0] / 2 - 0.5, PLUG[0] / 2 + 0.5, CHIN_H - WALL - 1, y_slot + 4, -1, PLUG[1] + 0.5))

    # Electronics bay, open to the back, with a rebate for the flush rear cover.
    r_in = R_OUTLINE - WALL
    bay = (cq.Workplane("XY").center(0, CHIN_H / 2).rect(*BAY).extrude(D - FRONT_WALL + 1)
           .edges("|Z").fillet(r_in).translate((0, 0, -1)))
    b = b.cut(bay)
    reb = (cq.Workplane("XY").center(0, CHIN_H / 2).rect(BAY[0] + 2.4, BAY[1] + 2.4).extrude(COVER_T + 1)
           .edges("|Z").fillet(r_in + 1.2).translate((0, 0, -1)))
    b = b.cut(reb)

    # OLED window (chamfered toward the viewer) and the PCB locating rebate.
    win = (cq.Workplane("XY").workplane(offset=D - FRONT_WALL - 0.01)
           .center(0, OLED_WIN_CY).rect(*OLED_WIN)
           .workplane(offset=FRONT_WALL + 0.02).rect(OLED_WIN[0] + 2.4, OLED_WIN[1] + 2.4).loft())
    b = b.cut(win)
    b = b.cut(box(-OLED_PCB[0] / 2, OLED_PCB[0] / 2, OLED_WIN_CY - 3.5 - OLED_PCB[1] / 2,
                  OLED_WIN_CY - 3.5 + OLED_PCB[1] / 2, D - FRONT_WALL - 1, D - FRONT_WALL + 0.6))

    # Microswitch: vertical rib under the ledge, lever slot through the ledge.
    # (full height, floor to ledge, so it prints standing up without support)
    rib_y0 = CHIN_H - WALL - 16
    b = b.union(box(SW_X - 2.4, SW_X, WALL - 0.1, CHIN_H - WALL + 0.1, COVER_T + 0.4, D - FRONT_WALL + 0.1))
    z_mid = PLATE_T + CASE_T / 2
    b = b.cut(box(SW_X - 0.5, SW_X - 0.5 + SW_SLOT[0], CHIN_H - WALL - 1, CHIN_H + 1,
                  z_mid - SW_SLOT[1] / 2, z_mid + SW_SLOT[1] / 2))
    for dz in (-SW_HOLE_PITCH / 2, SW_HOLE_PITCH / 2):
        slot = (cq.Workplane("YZ").center(rib_y0 + 9, SW_ZC + dz).slot2D(6.3, 2.3, 90)
                .extrude(5).translate((SW_X - 3.5, 0, 0)))
        b = b.cut(slot)

    # Power cable exit through the bottom, at the back (runs down the wall).
    b = b.cut(box(-8, 8, -1, WALL + 1, -1, COVER_T + 6.5))

    # Keyholes on either side of the puck.
    for sx in (-1, 1):
        x = sx * KEYHOLE_X
        y = PUCK_CY - 6
        shank = (cq.Workplane("XY").center(x, y + 5).slot2D(10 + KEYHOLE_SHANK, KEYHOLE_SHANK, 90)
                 .extrude(2.2).translate((0, 0, -0.1)))
        head = cq.Workplane("XY").center(x, y).circle(KEYHOLE_HEAD / 2).extrude(2.2).translate((0, 0, -0.1))
        cavity = (cq.Workplane("XY").center(x, y + 5).slot2D(10 + KEYHOLE_HEAD, KEYHOLE_HEAD, 90)
                  .extrude(3.4).translate((0, 0, 2.0)))
        b = b.cut(shank).cut(head).cut(cavity)
    return b


def rear_cover():
    r = R_OUTLINE - WALL + 1.2 - FIT
    c = (cq.Workplane("XY").center(0, CHIN_H / 2).rect(BAY[0] + 2.4 - 2 * FIT, BAY[1] + 2.4 - 2 * FIT)
         .extrude(COVER_T).edges("|Z").fillet(r))
    c = c.cut(box(-8, 8, -1, WALL + 1.5, -1, COVER_T + 1))           # cable notch
    # two small friction bumps on each long edge keep it in before it is hung
    for sx in (-1, 1):
        for y in (CHIN_H * 0.3, CHIN_H * 0.7):
            bump = (cq.Workplane("YZ").center(y, COVER_T / 2).circle(0.5).extrude(0.4)
                    .translate((sx * ((BAY[0] + 2.4) / 2 - FIT) - (0.4 if sx > 0 else 0), 0, 0)))
            c = c.union(bump)
    # finger notch to lift it out
    c = c.cut(cq.Workplane("XY").center(0, CHIN_H - WALL + 1.2).circle(5).extrude(COVER_T + 2).translate((0, 0, -1)))
    return c


# ------------------------------------------------------- reference models
def puck():
    return (cq.Workplane("XY").circle(PUCK_D / 2).extrude(PUCK_T - 0.1)
            .edges().fillet(1.5).translate((0, PUCK_CY, PLATE_T - PUCK_T + 0.05)))


def phone():
    return (cq.Workplane("XY").center(0, CHIN_H + 0.3 + (PHONE_H + 2 * CASE_EXTRA) / 2)
            .rect(CASE_W, PHONE_H + 2 * CASE_EXTRA).extrude(CASE_T)
            .edges("|Z").fillet(11).edges().fillet(2.5).translate((0, 0, PLATE_T + 0.3)))


def switch():
    z_mid = PLATE_T + CASE_T / 2
    s = box(SW_X, SW_X + 6.4, CHIN_H - WALL - 10.7, CHIN_H - WALL - 0.5, SW_ZC - 10, SW_ZC + 10)
    lever = box(SW_X + 1.5, SW_X + 4.9, CHIN_H - WALL - 0.5, CHIN_H + 2.0, z_mid - 5, z_mid + 4)
    return s.union(lever)


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    out = os.path.join(here, "out")
    os.makedirs(out, exist_ok=True)
    print(f"Overall: {W:.1f} W x {TOP_Y:.1f} H x {D:.1f} D mm   puck centre {PUCK_CY:.1f} mm")
    b = body()
    # print orientation: stand the body on its base (model Y -> printer Z)
    b_print = b.rotate((0, 0, 0), (1, 0, 0), 90)
    bb = b_print.val().BoundingBox()
    b_print = b_print.translate((0, -(bb.ymin + bb.ymax) / 2, -bb.zmin))
    parts = {"dock_body": b_print, "dock_rear_cover": rear_cover()}
    for name, wp in parts.items():
        ok = export_stl(wp, os.path.join(out, name + ".stl"))
        cq.exporters.export(b if name == "dock_body" else wp, os.path.join(out, name + ".step"))
        print(f"  {name}: watertight={ok}")
    ref = os.path.join(out, "reference")
    os.makedirs(ref, exist_ok=True)
    for name, wp in {"puck": puck(), "phone": phone(), "switch": switch()}.items():
        export_stl(wp, os.path.join(ref, name + ".stl"), tol=0.05)
    print("Wrote", ", ".join(parts))
