# =====================================================================
# Honda Zoomer / Ruckus NPS50 (2005) - parametric mechanical reference model
# Real-life scale. Dimensions in mm.
#
# Run:
#   & "C:\Program Files\FreeCAD 1.1\bin\FreeCADCmd.exe" cad\zoomer_2005_mechanical.py
#
# Output: cad/zoomer_2005_mechanical.step (clean parametric solids)
#
# This is a mechanical reference model (frame + suspension + drivetrain
# envelopes) suitable for packaging/donor-fit work. It is NOT an exact
# surface replica of the Honda Zoomer.
# Sources for key dims (2005 NPS50/Ruckus): wheelbase 1265, L 1860, W 735,
# H 1025, seat height 735, 10" wheels. Other dims are reasonable estimates.
# =====================================================================

import FreeCAD as App
import Part
import math

# --------------------------- PARAMETERS -------------------------------
WHEELBASE      = 1265.0
OVERALL_LENGTH = 1860.0
OVERALL_WIDTH  = 735.0
OVERALL_HEIGHT = 1025.0
SEAT_HEIGHT    = 735.0
GROUND_CLEAR   = 145.0
FORK_RAKE_DEG  = 26.5
FORK_TRAVEL    = 55.0       # front fork travel (reference)
SHOCK_TRAVEL   = 65.0       # rear shock travel

# 10" wheels (donor). Tire size ~120/90-10 / 130/90-10 look; model envelope.
RIM_DIA        = 254.0      # 10 inch
FRONT_TIRE_OD  = 405.0
REAR_TIRE_OD   = 405.0
FRONT_TIRE_W   = 110.0
REAR_TIRE_W    = 130.0

FRAME_TUBE     = 42.0
FRAME_WALL     = 3.0
SEAT_TUBE      = 28.0
SWINGARM_TUBE  = 48.0

DECK_Z         = 205.0      # footboard top surface
DECK_THICK     = 18.0
DECK_LEN       = 520.0
DECK_W         = 360.0

# Drivetrain / engine envelope (49cc liquid-cooled single, CVT) - approximate
ENGINE_L       = 340.0
ENGINE_W       = 260.0
ENGINE_H       = 280.0
ENGINE_Z       = 160.0      # bottom of engine above ground

# Battery/fuel area reference (Zoomer has under-seat area; we model box)
BOX_L          = 260.0
BOX_W          = 260.0
BOX_H          = 180.0
# ---------------------------------------------------------------------

doc = App.newDocument("Honda_Zoomer_2005")
objs = []

def add(shape, name, label=None, color=None):
    o = doc.addObject("Part::Feature", name)
    o.Shape = shape
    o.Label = label or name
    if color and hasattr(o, "ViewObject"):
        try:
            o.ViewObject.ShapeColor = color
        except Exception:
            pass
    objs.append(o)
    return o

def v(x,y,z): return App.Vector(x,y,z)

def cyl(r, h, base, axis, name, label, color=None):
    return add(Part.makeCylinder(r, h, base, axis), name, label, color)

def tube(p1, p2, od, wall=3.0, name="Tube", label=None, color=None):
    d = p2.sub(p1)
    L = d.Length
    if L < 0.1:
        return None
    outer = Part.makeCylinder(od/2.0, L, p1, d)
    inner = Part.makeCylinder(max(od/2.0 - wall, 0.5), L, p1, d)
    return add(outer.cut(inner), name, label, color)

def box(l,w,h, base, name, label, color=None):
    return add(Part.makeBox(l,w,h,base), name, label, color)

def filleted_box(l,w,h, base, r, name, label, color=None):
    b = Part.makeBox(l,w,h,base)
    try:
        edges = [e for e in b.Edges if e.Length in (w,h) or abs(e.Length - min(w,h)) < 0.1]
        # small cosmetic fillet on vertical-ish edges
        sel = [e for e in b.Edges if abs(e.Vertexes[0].z - e.Vertexes[1].z) > 1 and e.Length > min(l,w,h)-1]
        if sel:
            b = b.makeFillet(min(r, min(w,h)/3), sel[:8])
    except Exception:
        pass
    return add(b, name, label, color)

# Key points
rear_axle  = v(0.0, 0.0, REAR_TIRE_OD/2.0)
front_axle = v(WHEELBASE, 0.0, FRONT_TIRE_OD/2.0)
pivot      = v(WHEELBASE*0.36, 0.0, rear_axle.z + 95.0)  # swingarm pivot

# steering head location from rake
head_z = SEAT_HEIGHT + 120.0
head_x = front_axle.x - (head_z - front_axle.z) * math.tan(math.radians(FORK_RAKE_DEG))
steer_head = v(head_x, 0.0, head_z)

# --------------------------- WHEELS -----------------------------------
def make_wheel(center, tire_od, tire_w, name, label):
    r = tire_od/2.0
    rim_r = RIM_DIA/2.0
    y0 = -tire_w/2.0
    tire = Part.makeCylinder(r, tire_w, center.add(v(0,y0,0)), v(0,1,0))
    tire = tire.cut(Part.makeCylinder(rim_r+8, tire_w+2, center.add(v(0,y0-1,0)), v(0,1,0)))
    # round tire cross section by torus-like approximation: keep simple solids
    rim = Part.makeCylinder(rim_r+8, 40.0, center.add(v(0,-20,0)), v(0,1,0))
    rim = rim.cut(Part.makeCylinder(rim_r-12, 42.0, center.add(v(0,-21,0)), v(0,1,0)))
    hub = Part.makeCylinder(55.0, 70.0, center.add(v(0,-35,0)), v(0,1,0))
    hub = hub.cut(Part.makeCylinder(14.0, 90.0, center.add(v(0,-45,0)), v(0,1,0)))
    axle = Part.makeCylinder(12.0, tire_w + 60, center.add(v(0, -(tire_w+60)/2, 0)), v(0,1,0))
    # spokes simplified as discs
    disc = Part.makeCylinder(rim_r-10, 6.0, center.add(v(0,-3,0)), v(0,1,0))
    disc = disc.cut(Part.makeCylinder(60.0, 8.0, center.add(v(0,-4,0)), v(0,1,0)))
    return add(Part.makeCompound([tire, rim, hub, axle, disc]), name, label)

make_wheel(front_axle, FRONT_TIRE_OD, FRONT_TIRE_W, "FrontWheel", "Front wheel 10in")
make_wheel(rear_axle, REAR_TIRE_OD, REAR_TIRE_W, "RearWheel", "Rear wheel 10in")

# --------------------------- FRONT FORK / SUSPENSION ------------------
# Lower legs (sliders) from axle up
lower_len = 420.0
lower_top = v(front_axle.x - lower_len*math.sin(math.radians(FORK_RAKE_DEG)),
              0.0,
              front_axle.z + lower_len*math.cos(math.radians(FORK_RAKE_DEG)))
for side,sy in [("L",-85.0),("R",85.0)]:
    tube(front_axle.add(v(0,sy,0)), lower_top.add(v(0,sy,0)), 38.0, 4.0,
         f"ForkLower{side}", f"Front fork lower leg {side}")
    # upper stanchion
    upper_top = v(steer_head.x - 40*math.sin(math.radians(FORK_RAKE_DEG)),
                  sy,
                  steer_head.z - 40*math.cos(math.radians(FORK_RAKE_DEG)))
    tube(lower_top.add(v(0,sy,0)), upper_top, 30.0, 0.0,
         f"ForkUpper{side}", f"Front fork stanchion {side}")
    # dust seal / travel indicator ring
    seal_pos = lower_top.add(v(0,sy,0))
    add(Part.makeCylinder(22.0, 18.0, seal_pos.add(v(0,-9,0)), v(0,1,0)),
        f"ForkSeal{side}", f"Fork seal {side}")

# triple clamps
clamp_y = 95.0
lower_clamp_z = lower_top.z - 20
upper_clamp_z = steer_head.z - 40
for name,z in [("LowerTriple", lower_clamp_z), ("UpperTriple", upper_clamp_z)]:
    b = Part.makeBox(70.0, clamp_y*2, 35.0, v(steer_head.x - 35 - (steer_head.z-z)*math.tan(math.radians(FORK_RAKE_DEG)), -clamp_y, z-17))
    # holes visual not needed; keep solid
    add(b, name, name)

# steering stem
stem_bottom = v(steer_head.x - (steer_head.z-lower_clamp_z)*math.tan(math.radians(FORK_RAKE_DEG)), 0.0, lower_clamp_z-40)
stem_top = v(steer_head.x + 30*math.tan(math.radians(FORK_RAKE_DEG)), 0.0, steer_head.z + 40)
tube(stem_bottom, stem_top, 34.0, 4.0, "SteeringStem", "Steering stem / head tube")

# handlebar
bar_center = v(stem_top.x - 60, 0.0, stem_top.z + 90)
# riser
tube(stem_top, bar_center, 28.0, 3.0, "BarRiser", "Handlebar riser")
# bar
tube(bar_center.add(v(0,-360,0)), bar_center.add(v(0,360,0)), 22.2, 2.5, "Handlebar", "Handlebar")
# grips
for side,sy in [("L",-360),("R",360)]:
    add(Part.makeCylinder(18.0, 120.0, bar_center.add(v(0, sy - (60 if sy<0 else 0), 0)), v(0,1,0)),
        f"Grip{side}", f"Grip {side}")
# mirrors
for side,sy in [("L",-320),("R",320)]:
    mbase = bar_center.add(v(-20, sy, 10))
    mtop = mbase.add(v(-50, 0, 100))
    tube(mbase, mtop, 10.0, 0.0, f"MirrorStem{side}", f"Mirror stem {side}")
    add(Part.makeCylinder(55.0, 8.0, mtop.add(v(0,-4,0)), v(0,1,0)), f"Mirror{side}", f"Mirror {side}")

# headlight (Zoomer has twin round lights, simplified)
for i,sy in enumerate([-70.0, 70.0]):
    hc = v(head_x + 120, sy, head_z - 40)
    shell = Part.makeSphere(55.0, hc)
    shell = shell.cut(Part.makeBox(120,120,120, hc.add(v(-10,-60,-60))))
    add(shell, f"Headlight{i+1}", f"Headlight {i+1}")

# --------------------------- FRAME ------------------------------------
# Main backbone: steering head down to under-seat then to pivot area
neck = steer_head
down_front = v(head_x + 180, 0.0, DECK_Z + 40)
mid = v(WHEELBASE*0.55, 0.0, DECK_Z)
rear_upper = v(WHEELBASE*0.20, 0.0, SEAT_HEIGHT - 120)
seat_back = v(-120.0, 0.0, SEAT_HEIGHT - 60)

tube(neck, down_front, FRAME_TUBE, FRAME_WALL, "FrameDown", "Frame down tube")
tube(down_front, mid, FRAME_TUBE, FRAME_WALL, "FrameFloor", "Frame floor rail")
tube(mid, pivot, FRAME_TUBE, FRAME_WALL, "FrameRear", "Frame rear support")
tube(neck, rear_upper, FRAME_TUBE, FRAME_WALL, "FrameTop", "Frame top rail")
tube(rear_upper, seat_back, SEAT_TUBE, 2.5, "SeatRail", "Seat rail / subframe")
tube(seat_back, pivot, FRAME_TUBE, FRAME_WALL, "RearStay", "Rear stay")

# side floor rails (left/right)
for side,sy in [("L",-DECK_W/2+20),("R",DECK_W/2-20)]:
    tube(v(down_front.x, sy, DECK_Z), v(mid.x, sy, DECK_Z), 30.0, 2.5, f"FloorRail{side}", f"Floor rail {side}")
    tube(v(mid.x, sy, DECK_Z), v(pivot.x, sy, pivot.z), 30.0, 2.5, f"RearRail{side}", f"Rear rail {side}")
    # cross brace
    tube(v(mid.x, -DECK_W/2+20, DECK_Z), v(mid.x, DECK_W/2-20, DECK_Z), 25.0, 2.5, f"Cross{side}", f"Cross brace")

# engine hanger brackets
tube(v(pivot.x, -60, pivot.z), v(pivot.x, 60, pivot.z), 25.0, 0.0, "PivotAxle", "Swingarm pivot axle")

# --------------------------- REAR SWINGARM / SUSPENSION ----------------
# swingarm arms from pivot to rear axle
for side,sy in [("L",-90.0),("R",90.0)]:
    tube(pivot.add(v(0,sy,0)), rear_axle.add(v(0,sy,0)), SWINGARM_TUBE, 4.0, f"Swingarm{side}", f"Swingarm {side}")
# swingarm cross
tube(pivot.add(v(0,-90,0)), pivot.add(v(0,90,0)), 40.0, 3.0, "SwingarmCrossF", "Swingarm front cross")
tube(rear_axle.add(v(0,-90,0)), rear_axle.add(v(0,90,0)), 35.0, 3.0, "SwingarmCrossR", "Swingarm rear cross")

# rear shock (monoshock style reference, mounted pivot-to-frame)
shock_bottom = v(pivot.x - 60, 0.0, pivot.z + 30)
shock_top = v(pivot.x - 200, 0.0, SEAT_HEIGHT - 180)
tube(shock_bottom, shock_top, 42.0, 0.0, "ShockBody", "Rear shock body")
tube(shock_bottom, shock_bottom.add(shock_top.sub(shock_bottom).normalize().multiply(90)), 28.0, 0.0, "ShockRod", "Rear shock rod")
# spring coil approximation (rings)
shock_dir = shock_top.sub(shock_bottom)
shock_len = shock_dir.Length
shock_dir_n = v(shock_dir.x/shock_len, shock_dir.y/shock_len, shock_dir.z/shock_len)
for i in range(8):
    t = 0.25 + i*0.06
    p = shock_bottom.add(shock_dir.multiply(t))
    add(Part.makeTorus(30.0, 5.0, p, shock_dir_n), f"ShockSpring{i}", "Shock spring coil")

# --------------------------- ENGINE / DRIVETRAIN ----------------------
# Engine sits in front of rear wheel, below seat area (CVT scooter layout)
eng_base = v(pivot.x - ENGINE_L*0.65, -ENGINE_W/2, ENGINE_Z)
engine = Part.makeBox(ENGINE_L, ENGINE_W, ENGINE_H, eng_base)
# cylinder/head bump
cyl_base = v(pivot.x - 60, 0.0, ENGINE_Z + ENGINE_H)
head = Part.makeCylinder(55.0, 110.0, cyl_base, v(-0.3,0,1))
add(engine.fuse(head), "Engine", "Engine envelope (49cc liquid-cooled single)")

# CVT case on left
cvt = Part.makeBox(180.0, 70.0, 220.0, v(pivot.x - 140, -ENGINE_W/2 - 60, ENGINE_Z + 20))
add(cvt, "CVTCase", "CVT transmission case")

# exhaust
ex_start = v(pivot.x - 120, 80, ENGINE_Z + 90)
ex_mid = v(pivot.x - 260, 120, ENGINE_Z + 60)
ex_end = v(-60.0, 150.0, ENGINE_Z + 40)
tube(ex_start, ex_mid, 32.0, 2.0, "Exhaust1", "Exhaust header")
tube(ex_mid, ex_end, 38.0, 2.0, "Exhaust2", "Exhaust pipe")
add(Part.makeCylinder(45.0, 220.0, ex_end, v(-1,0.2,0)), "Muffler", "Muffler")

# radiator (small, front area)
rad = Part.makeBox(40.0, 220.0, 180.0, v(down_front.x + 60, -110, DECK_Z + 60))
add(rad, "Radiator", "Radiator")

# --------------------------- BRAKES -----------------------------------
for name,center,yoff in [("FrontBrake", front_axle, 45), ("RearBrake", rear_axle, 55)]:
    disc = Part.makeCylinder(95.0, 4.0, center.add(v(0,yoff,0)), v(0,1,0))
    disc = disc.cut(Part.makeCylinder(35.0, 6.0, center.add(v(0,yoff-1,0)), v(0,1,0)))
    add(disc, name+"Disc", f"{name} disc")
    cal = Part.makeBox(70.0, 35.0, 55.0, center.add(v(40, yoff-5, 20)))
    add(cal, name+"Caliper", f"{name} caliper")

# --------------------------- BODY / DECK / SEAT -----------------------
# footboard
add(Part.makeBox(DECK_LEN, DECK_W, DECK_THICK, v(mid.x - DECK_LEN + 40, -DECK_W/2, DECK_Z)),
    "Deck", "Footboard / deck")

# front frame cover (simple shell block)
front_cover = Part.makeBox(260.0, 220.0, 420.0, v(front_axle.x - 260, -110, front_axle.z - 40))
add(front_cover, "FrontCover", "Front cover / battery box area")

# under-seat storage box
box_base = v(mid.x - BOX_L - 20, -BOX_W/2, DECK_Z + 10)
add(Part.makeBox(BOX_L, BOX_W, BOX_H, box_base), "StorageBox", "Under-seat storage / battery area")

# seat
seat = Part.makeBox(520.0, 300.0, 70.0, v(seat_back.x + 30, -150, SEAT_HEIGHT - 70))
try:
    seat = seat.makeFillet(20.0, [e for e in seat.Edges if e.Length == 300.0][:4])
except Exception:
    pass
add(seat, "Seat", "Seat")

# rear fender
fender = Part.makeBox(260.0, REAR_TIRE_W + 60, 18.0, v(rear_axle.x - 200, -(REAR_TIRE_W+60)/2, rear_axle.z + 140))
add(fender, "RearFender", "Rear fender")

# tail light
add(Part.makeBox(40.0, 180.0, 60.0, v(-150.0, -90.0, SEAT_HEIGHT - 120)), "TailLight", "Tail light")

# foot pegs
for side,sy in [("L",-DECK_W/2 - 20),("R",DECK_W/2 + 20)]:
    add(Part.makeCylinder(18.0, 70.0, v(mid.x - 120, sy - (35 if sy<0 else -35), DECK_Z-10), v(0,1 if sy>0 else -1,0)),
        f"FootPeg{side}", f"Foot peg {side}")

# kickstand
ks_top = v(mid.x - 80, -120, DECK_Z)
ks_bot = v(mid.x - 20, -220, 20)
tube(ks_top, ks_bot, 16.0, 0.0, "Kickstand", "Kickstand")

# center stand reference
for side,sy in [("L",-120),("R",120)]:
    tube(v(pivot.x-40, sy, ENGINE_Z), v(pivot.x-40, sy, 10), 14.0, 0.0, f"StandLeg{side}", f"Center stand leg {side}")
tube(v(pivot.x-40, -120, 10), v(pivot.x-40, 120, 10), 14.0, 0.0, "StandFoot", "Center stand foot")

# --------------------------- FINALIZE ---------------------------------
doc.recompute()
grp = doc.addObject("App::DocumentObjectGroup", "Zoomer_2005")
for o in objs:
    grp.addObject(o)
doc.recompute()

out = App.getUserAppDataDir()  # fallback
import os
script_dir = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(script_dir, "zoomer_2005_mechanical.step")
Part.export(objs, out)

# also export a smaller STL for quick viewing (mesh, but controlled)
stl_out = os.path.join(script_dir, "zoomer_2005_mechanical.stl")
try:
    mesh = doc.addObject("Mesh::Feature", "MeshTmp")
    import MeshPart
    compound = Part.makeCompound([o.Shape for o in objs])
    mesh.Mesh = MeshPart.meshFromShape(Shape=compound, LinearDeflection=2.0, AngularDeflection=0.5, Relative=False)
    mesh.Mesh.write(stl_out)
    doc.removeObject(mesh.Name)
    stl_size = os.path.getsize(stl_out)
except Exception as e:
    stl_size = None
    print("STL export skipped:", e)

bb = Part.makeCompound([o.Shape for o in objs]).BoundBox
step_size = os.path.getsize(out)
print("STEP:", out)
print("STEP size bytes:", step_size)
if stl_size:
    print("STL:", stl_out, "bytes:", stl_size)
print("Bounding box mm: X=%.1f Y=%.1f Z=%.1f" % (bb.XLength, bb.YLength, bb.ZLength))
print("Parts:", len(objs))
