# =====================================================================
# VoltForge Apex 12 - Parametric donor chassis reference model
# Based on 2005 Honda Zoomer / Ruckus (NPS50) published dimensions
#
# Run with FreeCAD:  FreeCAD zoomer_chassis.py
# Or in FreeCAD Python console:  exec(open("zoomer_chassis.py").read())
#
# Exports a clean parametric STEP (< 2 MB), NOT a 970 MB triangle mesh.
# All dimensions in mm. Edit the PARAMETERS block to match your build.
# =====================================================================

import FreeCAD as App
import Part
import math

# ---------------------- PARAMETERS (mm / deg) -------------------------
WHEELBASE      = 1265.0   # published NPS50
OVERALL_LENGTH = 1860.0   # published NPS50
OVERALL_WIDTH  = 735.0    # published NPS50
SEAT_HEIGHT    = 735.0    # published NPS50
WHEEL_DIA      = 254.0    # 10" rim; set 305.0 for 12" motor kit wheel
TIRE_OD        = 380.0    # approx 10" tire OD; set ~430 for 12" 90/90-12
TIRE_WIDTH     = 110.0
FORK_RAKE_DEG  = 26.0     # typical scooter steering head angle from vertical
FRAME_TUBE_OD  = 40.0     # backbone / underbone tube
SWINGARM_OD    = 45.0
DECK_HEIGHT    = 300.0    # footboard height (estimate; adjust to donor)
DECK_LENGTH    = 620.0
DECK_WIDTH     = 420.0
BATTERY_L      = 380.0    # 72V 30Ah LiFePO4 box - adjust to real pack
BATTERY_W      = 220.0
BATTERY_H      = 220.0
# ---------------------------------------------------------------------

doc = App.newDocument("VoltForge_Chassis")
R = TIRE_OD / 2.0

# Axis: X = forward, Y = left/right, Z = up
# Rear axle at X=0, front axle at X=WHEELBASE, ground at Z=0
rear_axle  = App.Vector(0.0, 0.0, R)
front_axle = App.Vector(WHEELBASE, 0.0, R)

objs = []

def add_part(shape, name, label=None):
    o = doc.addObject("Part::Feature", name)
    o.Shape = shape
    o.Label = label or name
    objs.append(o)
    return o

def tube(p1, p2, od, wall=3.0, name="Tube"):
    d = p2.sub(p1)
    length = d.Length
    outer = Part.makeCylinder(od/2.0, length, p1, d)
    if wall > 0:
        inner = Part.makeCylinder(od/2.0 - wall, length, p1, d)
        return outer.cut(inner)
    return outer

def wheel(center, name):
    tire  = Part.makeCylinder(R, TIRE_WIDTH,
              center.sub(App.Vector(0, TIRE_WIDTH/2, 0)), App.Vector(0,1,0))
    tire  = tire.cut(Part.makeCylinder(WHEEL_DIA/2.0, TIRE_WIDTH + 2,
              center.sub(App.Vector(0, TIRE_WIDTH/2 + 1, 0)), App.Vector(0,1,0)))
    rim   = Part.makeCylinder(WHEEL_DIA/2.0, 60.0,
              center.sub(App.Vector(0, 30.0, 0)), App.Vector(0,1,0))
    rim   = rim.cut(Part.makeCylinder(WHEEL_DIA/2.0 - 18.0, 62.0,
              center.sub(App.Vector(0, 31.0, 0)), App.Vector(0,1,0)))
    axle  = Part.makeCylinder(12.0, TIRE_WIDTH + 80.0,
              center.sub(App.Vector(0, (TIRE_WIDTH+80)/2, 0)), App.Vector(0,1,0))
    return Part.makeCompound([tire, rim, axle])

# --- Wheels ---
add_part(wheel(rear_axle,  "Rear"),  "RearWheel",  "Rear wheel (hub motor location)")
add_part(wheel(front_axle, "Front"), "FrontWheel", "Front wheel")

# --- Underbone / backbone frame (simple, editable) ---
steering_head = App.Vector(
    front_axle.x - (SEAT_HEIGHT - R) * math.tan(math.radians(FORK_RAKE_DEG)),
    0.0,
    SEAT_HEIGHT
)
swingarm_pivot = App.Vector(WHEELBASE * 0.38, 0.0, R + 70.0)

# Fork: from steering head down to front axle
add_part(tube(steering_head, front_axle, 36.0, 3.0), "Fork", "Front fork (2 legs simplified)")

# Rear swingarm
add_part(tube(swingarm_pivot, rear_axle, SWINGARM_OD, 3.5), "Swingarm", "Rear swingarm")

# Main underbone spine: steering head -> low cradle -> swingarm pivot
cradle_front = App.Vector(WHEELBASE * 0.72, 0.0, DECK_HEIGHT - 30.0)
cradle_rear  = App.Vector(WHEELBASE * 0.28, 0.0, DECK_HEIGHT - 30.0)
add_part(tube(steering_head, cradle_front, FRAME_TUBE_OD, 3.0), "SpineFront", "Frame spine front")
add_part(tube(cradle_front,  cradle_rear,  FRAME_TUBE_OD, 3.0), "SpineMid",   "Frame underbone")
add_part(tube(cradle_rear,   swingarm_pivot, FRAME_TUBE_OD, 3.0), "SpineRear", "Frame spine rear")

# Steering column / handlebar stem
stem_top = App.Vector(
    steering_head.x - 120.0 * math.tan(math.radians(FORK_RAKE_DEG)),
    0.0,
    steering_head.z + 120.0
)
add_part(tube(steering_head, stem_top, 32.0, 3.0), "Stem", "Steering stem")
add_part(tube(stem_top.sub(App.Vector(0, 320, 0)),
              stem_top.add(App.Vector(0, 320, 0)), 22.0, 2.5), "Handlebar", "Handlebar")

# --- Footboard / floor ---
deck = Part.makeBox(DECK_LENGTH, DECK_WIDTH, 20.0,
        App.Vector(cradle_front.x - DECK_LENGTH, -DECK_WIDTH/2, DECK_HEIGHT))
add_part(deck, "Deck", "Footboard / deck")

# --- Seat block (reference envelope) ---
seat_x = cradle_rear.x - 120.0
seat = Part.makeBox(480.0, 320.0, 60.0,
        App.Vector(seat_x - 480.0, -160.0, SEAT_HEIGHT - 60.0))
add_part(seat, "SeatRef", "Seat reference envelope")

# --- Battery box reference (under deck) ---
batt_x = cradle_rear.x + 120.0
batt = Part.makeBox(BATTERY_L, BATTERY_W, BATTERY_H,
        App.Vector(batt_x - BATTERY_L/2, -BATTERY_W/2, DECK_HEIGHT - BATTERY_H))
add_part(batt, "BatteryBoxRef", "72V 30Ah battery envelope")

# --- Motor envelope (rear hub) ---
add_part(Part.makeCylinder(140.0, 90.0,
         rear_axle.sub(App.Vector(0, 45, 0)), App.Vector(0,1,0)),
         "MotorRef", "3kW hub motor envelope")

doc.recompute()

# Group everything
grp = doc.addObject("App::DocumentObjectGroup", "VoltForge_Apex_12")
for o in objs:
    grp.addObject(o)
doc.recompute()

# Export clean STEP
out = "/".join(__file__.replace("\\", "/").split("/")[:-1]) + "/zoomer_chassis_reference.step"
Part.export(objs, out)

# Report solid volume and bounding box
bb = Part.makeCompound([o.Shape for o in objs]).BoundBox
print("Exported:", out)
print("Bounding box (mm): X=%.1f  Y=%.1f  Z=%.1f" % (bb.XLength, bb.YLength, bb.ZLength))
print("Parts:", len(objs))
