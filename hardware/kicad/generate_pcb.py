# Genereert de P1 meter PCB v2 als KiCad 7 bord (footprints, nets, sporen, GND-vlakken).
import sys, os, pcbnew
from pcbnew import VECTOR2I, FromMM as MM

OUT = sys.argv[1]
L = "/usr/share/kicad/footprints/"
P1LIB = os.path.join(os.path.dirname(os.path.abspath(__file__)), "P1meter.pretty")
LCSC = {}  # ref -> LCSC nummer (JLCPCB montage)
W, H = 52.0, 50.0

b = pcbnew.BOARD()
ds = b.GetDesignSettings()
ds.SetCopperLayerCount(2)
ds.m_NetSettings.m_DefaultNetClass.SetClearance(MM(0.2))
ds.m_NetSettings.m_DefaultNetClass.SetTrackWidth(MM(0.3))
ds.m_CopperEdgeClearance = MM(0.3)

nets = {}
def net(name):
    if name not in nets:
        n = pcbnew.NETINFO_ITEM(b, name); b.Add(n); nets[name] = n
    return nets[name]

def P(x, y): return VECTOR2I(MM(x), MM(y))

def fp(lib, name, ref, val, x, y, rot=0, padnets=None, hide_val=True):
    f = pcbnew.FootprintLoad(P1LIB if lib == "P1meter" else L + lib + ".pretty", name); f.SetFPID(pcbnew.LIB_ID(lib, name))
    f.SetReference(ref); f.SetValue(val)
    b.Add(f)
    f.SetOrientationDegrees(rot)
    f.SetPosition(P(x, y))
    if hide_val: f.Value().SetVisible(False)
    f.Reference().SetTextSize(P(1.0, 1.0)); f.Reference().SetTextThickness(MM(0.15))
    # opruimen: piepkleine markeringsrondjes en opdruk buiten de bordrand
    for g in list(f.GraphicalItems()):
        if g.GetLayer() == pcbnew.F_SilkS and g.GetClass() in ("FP_SHAPE", "PCB_SHAPE", "MGRAPHIC"):
            if g.GetShape() == pcbnew.SHAPE_T_CIRCLE and g.GetRadius() < MM(0.2): g.SetLayer(pcbnew.Dwgs_User); continue
            if min(g.GetStart().x, g.GetEnd().x) < MM(0.4): g.SetLayer(pcbnew.Dwgs_User)
    for p in f.Pads():
        n = (padnets or {}).get(p.GetNumber())
        if n: p.SetNet(net(n))
    return f

def padpos(f, num):
    for p in f.Pads():
        if p.GetNumber() == num:
            q = p.GetPosition(); return (pcbnew.ToMM(q.x), pcbnew.ToMM(q.y))
    raise KeyError(num)

def track(pts, n, w=0.3, layer=pcbnew.F_Cu):
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        t = pcbnew.PCB_TRACK(b); t.SetStart(P(x1, y1)); t.SetEnd(P(x2, y2))
        t.SetWidth(MM(w)); t.SetLayer(layer); t.SetNet(net(n)); b.Add(t)

def via(x, y, n, d=0.7, drill=0.35):
    v = pcbnew.PCB_VIA(b); v.SetPosition(P(x, y)); v.SetWidth(MM(d)); v.SetDrill(MM(drill))
    v.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu); v.SetNet(net(n)); b.Add(v)

def text(s, x, y, size=1.2, layer=pcbnew.F_SilkS, thick=0.18, bold=False, just=0, rot=0):
    t = pcbnew.PCB_TEXT(b); t.SetText(s); t.SetPosition(P(x, y)); t.SetLayer(layer)
    t.SetTextSize(P(size, size)); t.SetTextThickness(MM(thick)); t.SetBold(bold)
    if just < 0: t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_LEFT)
    if layer in (pcbnew.B_SilkS, pcbnew.B_Cu): t.SetMirrored(True)
    if rot: t.SetTextAngleDegrees(rot)
    b.Add(t)

def line(x1, y1, x2, y2, layer=pcbnew.F_SilkS, w=0.15):
    s = pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetStart(P(x1, y1)); s.SetEnd(P(x2, y2))
    s.SetLayer(layer); s.SetWidth(MM(w)); b.Add(s)

def arc(cx, cy, sx, sy, ang, layer=pcbnew.Edge_Cuts, w=0.1):
    s = pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetCenter(P(cx, cy)); s.SetStart(P(sx, sy))
    s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(ang, pcbnew.DEGREES_T)); s.SetLayer(layer); s.SetWidth(MM(w)); b.Add(s)

# ---------- bordrand (afgeronde hoeken r=2) ----------
r = 2.0
E = pcbnew.Edge_Cuts
line(r, 0, W - r, 0, E, 0.1); line(W, r, W, H - r, E, 0.1); line(W - r, H, r, H, E, 0.1); line(0, H - r, 0, r, E, 0.1)
arc(W - r, r, W - r, 0, 90); arc(W - r, H - r, W, H - r, 90); arc(r, H - r, r, H, 90); arc(r, r, 0, r, 90)

# ---------- onderdelen ----------
# Alle gemonteerde onderdelen gebruiken de footprint van het JLCPCB/LCSC onderdeel (EasyEDA), zodat
# positie en rotatie in het montagebestand (CPL) kloppen.
# USB-C (alleen voeding), opening naar links, steekt ~1 mm over de rand
USB_CY = 13.0
J2 = fp("P1meter", "USB-C_6P_C456012", "J2", "USB-C 5V",
        3.63, USB_CY, -90, {"A9": "VBUS", "B9": "VBUS", "A5": "CC1", "B5": "CC2", "A12": "GND", "B12": "GND", "7": "GND"})
# RJ12 (P1), opening naar links
J1 = fp("P1meter", "RJ12_6P6C_C3097716", "J1", "RJ12 P1",
        15.5, 34.5, 0, {"1": "P1_5V", "2": "+5V", "3": "GND", "5": "DATA", "6": "GND"})
# Module op twee vrouwelijke headers: J3 = rij RST..3V3 (boven), J4 = rij TX..5V (onder)
HX = 40.89
J3 = fp("P1meter", "Header_1x8_F_C27438", "J3", "Header 1x8", HX, 13.57, 0, {"1": "+3V3"})
J4 = fp("P1meter", "Header_1x8_F_C27438", "J4", "Header 1x8", HX, 36.43, 0, {"1": "+5V", "2": "GND", "7": "DATA"})
D2 = fp("P1meter", "SMA_C2480", "D2", "SS14", 12.5, 17.0, 180, {"1": "+5V", "2": "VBUS"})
D1 = fp("P1meter", "SMA_C2480", "D1", "SS14", 21.0, 31.0, -90, {"1": "+5V", "2": "P1_5V"})
C1 = fp("P1meter", "CP_D8.0_P3.50_C2943989", "C1", "470uF 16V", 18.5, 22.6, 180, {"1": "+5V", "2": "GND"})
C2 = fp("P1meter", "C0805_LCSC", "C2", "100nF", 28.0, 39.9, 0, {"1": "+5V", "2": "GND"})
R1 = fp("P1meter", "R0805_LCSC", "R1", "10k", 45.0, 31.0, 90, {"1": "+3V3", "2": "DATA"})
R2 = fp("P1meter", "R0805_LCSC", "R2", "5k1", 10.9, 11.7, 0, {"1": "CC1", "2": "GND"})
R3 = fp("P1meter", "R0805_LCSC", "R3", "5k1", 10.9, 14.3, 0, {"1": "CC2", "2": "GND"})
LCSC.update({"J1": "C3097716", "J2": "C456012", "J3": "C27438", "J4": "C27438", "D1": "C2480", "D2": "C2480",
             "C1": "C2943989", "C2": "C49678", "R1": "C17414", "R2": "C27834", "R3": "C27834"})
for ref, code in LCSC.items():
    f = b.FindFootprintByReference(ref); f.SetProperty("LCSC", code)
for i, (hx, hy) in enumerate([(3.5, 3.5), (48.5, 3.5), (3.5, 46.5), (48.5, 46.5)]):
    h = fp("MountingHole", "MountingHole_3.2mm_M3", f"H{i+1}", "M3", hx, hy)
    h.Reference().SetVisible(False)

# referentieteksten op handige plekken
def refat(f, x, y, rot=0):
    f.Reference().SetPosition(P(x, y)); f.Reference().SetTextAngleDegrees(rot)
refat(J2, 4.0, 6.2); refat(J1, 9.5, 42.6); refat(D2, 17.2, 16.2); refat(D1, 25.0, 31.0, 90)
refat(C1, 13.2, 22.6, 90); refat(C2, 25.0, 40.0, 90); refat(R1, 42.5, 31.0, 90)
refat(R2, 14.9, 11.7); refat(R3, 14.9, 14.3); refat(J3, 40.9, 10.0); refat(J4, 40.9, 40.2)

pp = lambda f, n: padpos(f, n)

# ---------- sporen ----------
# USB-C: VBUS beide pinnen -> via's, verbonden via de onderkant
a9, b9 = pp(J2, "A9"), pp(J2, "B9")
track([b9, (7.4, 11.0)], "VBUS", 0.5); via(7.4, 11.0, "VBUS", 0.8, 0.4)
track([a9, (7.4, 15.0)], "VBUS", 0.5); via(7.4, 15.0, "VBUS", 0.8, 0.4)
track([(7.4, 11.0), (7.4, 15.0)], "VBUS", 0.6, pcbnew.B_Cu)
track([(7.4, 15.0), pp(D2, "2")], "VBUS", 0.8)
# CC-weerstanden
a5, b5 = pp(J2, "A5"), pp(J2, "B5")
track([a5, (8.6, a5[1]), (9.4, 11.7), pp(R2, "1")], "CC1", 0.25)
track([b5, (8.6, b5[1]), (9.4, 14.3), pp(R3, "1")], "CC2", 0.25)
# GND via's bij SMD GND-pads
for (x, y), pad in [((7.2, 9.3), pp(J2, "B12")), ((7.2, 16.7), pp(J2, "A12")),
                    ((13.1, 11.7), pp(R2, "2")), ((13.1, 14.3), pp(R3, "2")), ((30.3, 41.0), pp(C2, "2"))]:
    track([pad, (x, y)], "GND", 0.4); via(x, y, "GND")

# 5V: D2 kathode -> verzamelpunt x=21 -> D1 kathode; C1+ ; RTS ; module 5V ; C2
k2, k1, c1p = pp(D2, "1"), pp(D1, "1"), pp(C1, "1")
track([k2, (21.0, k2[1]), (21.0, k1[1])], "+5V", 1.0)
track([c1p, (21.0, c1p[1])], "+5V", 1.0)
rts = pp(J1, "2")
track([rts, (rts[0], 28.6), (21.0, 28.6)], "+5V", 0.6)
p9 = pp(J4, "1")
track([(21.0, 27.6), (23.8, 27.6), (23.8, p9[1]), p9], "+5V", 1.0)
c2p = pp(C2, "1")
track([c2p, (c2p[0], p9[1])], "+5V", 0.6)
# P1 5V: RJ12 pin 1 -> D1 anode
j1p1, a1 = pp(J1, "1"), pp(D1, "2")
track([j1p1, (19.2, j1p1[1]), (a1[0], a1[1] - 0.15), a1], "P1_5V", 0.8)
# DATA: RJ12 pin 5 -> RX ; pull-up R1 -> 3V3
j1p5, rx, r1d, r1v, p8 = pp(J1, "5"), pp(J4, "7"), pp(R1, "2"), pp(R1, "1"), pp(J3, "1")
track([j1p5, (19.5, j1p5[1] + 2.2), (19.5, 42.5), (rx[0], 42.5), rx], "DATA", 0.3)
track([r1d, (rx[0], r1d[1] + (rx[0] - r1d[0])), rx], "DATA", 0.3)
track([p8, (p8[0], r1v[1] - (r1v[0] - p8[0])), r1v], "+3V3", 0.4)

# extra GND-stiksels
for x, y in [(10, 4.5), (26, 6), (36, 6), (46, 8.5), (27, 44.5), (38, 46.5), (14, 45), (22, 44.2),
             (28, 30), (36, 32), (42, 15.6), (25.5, 17.5), (8.8, 20.5)]:
    via(x, y, "GND")

# ---------- GND-vlakken boven en onder ----------
for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
    z = pcbnew.ZONE(b); z.SetLayer(layer); z.SetNet(net("GND"))
    o = z.Outline(); o.NewOutline()
    for x, y in [(0, 0), (W, 0), (W, H), (0, H)]: o.Append(MM(x), MM(y))
    z.SetLocalClearance(MM(0.3)); z.SetMinThickness(MM(0.25))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(MM(0.4)); z.SetThermalReliefSpokeWidth(MM(0.5))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    b.Add(z)

# geen koper onder het begin van de antenne (rand van het bord)
ka = pcbnew.ZONE(b); ka.SetIsRuleArea(True); ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu); ka.SetLayerSet(ls)
ka.SetDoNotAllowCopperPour(True); ka.SetDoNotAllowTracks(True); ka.SetDoNotAllowVias(True)
ka.SetDoNotAllowPads(False); ka.SetDoNotAllowFootprints(False)
ko = ka.Outline(); ko.NewOutline()
for x, y in [(51.0, 11.0), (W, 11.0), (W, 39.0), (51.0, 39.0)]: ko.Append(MM(x), MM(y))
ka.SetZoneName("antenne"); b.Add(ka)

# ---------- silkscreen ----------
text("tedzor · P1 meter v2", 26.5, 3.0, 1.6, bold=True, thick=0.3)
text("github.com/wpbezemer/esp8266_p1meter", 26.0, 47.6, 1.1, thick=0.17)
text("USB-C", 9.0, 7.0, 0.9, thick=0.15); text("5V", 9.0, 8.3, 0.9, thick=0.15)
text("P1", 4.5, 26.2, 1.2, bold=True, thick=0.22)
text("ANTENNE →", 44.0, 25.0, 1.0, thick=0.15)
text("USB ←", 27.5, 25.0, 0.9, thick=0.15)
for num, lab in [("1", "5V"), ("2", "G"), ("7", "RX"), ("8", "TX")]:
    x, y = pp(J4, num); text(lab, x, y - 2.3, 0.8, thick=0.13)
for num, lab in [("1", "3V3"), ("8", "RST")]:
    x, y = pp(J3, num); text(lab, x, y + 2.3, 0.8, thick=0.13)
# module-omtrek (rechts loopt de module door over de rand: antenne)
mx0, my0, mx1, my1 = 23.5, 11.6, 51.6, 38.4
line(mx0, my0, mx1, my0); line(mx0, my1, mx1, my1); line(mx0, my0, mx0, my1)
text("D1 mini / C3 mini", 37.5, 20.5, 1.2, thick=0.2)
# achterkant
text("tedzor P1 meter v2", 37.5, 18.5, 1.5, pcbnew.B_SilkS, 0.25, True)
text("github.com/wpbezemer/esp8266_p1meter", 37.5, 21.2, 0.85, pcbnew.B_SilkS, 0.14)
text("D1 mini: 4 MB, niet Lite", 37.5, 24.6, 0.85, pcbnew.B_SilkS, 0.14)
text("C3 mini: RX = GPIO20", 37.5, 26.4, 0.85, pcbnew.B_SilkS, 0.14)
text("Rechte RJ12 kabel (pin 1 = pin 1)", 37.5, 28.2, 0.85, pcbnew.B_SilkS, 0.14)

b.Save(OUT)
b2 = pcbnew.LoadBoard(OUT)
pcbnew.ZONE_FILLER(b2).Fill(b2.Zones())
b2.Save(OUT)
import os, json
d = os.path.dirname(os.path.abspath(OUT)); base = os.path.splitext(os.path.basename(OUT))[0]
os.makedirs(d + "/P1meter.pretty", exist_ok=True)
done = set()
for f in b2.GetFootprints():
    if f.GetFPID().GetLibNickname().wx_str() != "P1meter": continue
    nm = f.GetFPID().GetLibItemName().wx_str()
    if nm in done: continue
    done.add(nm)
    g = pcbnew.FOOTPRINT(f); g.SetOrientationDegrees(0); g.SetPosition(P(0, 0))
    for p in g.Pads(): p.SetNetCode(0)
    g.SetReference("REF**"); g.SetValue(nm)
    pcbnew.FootprintSave(d + "/P1meter.pretty", g)
libs = sorted({f.GetFPID().GetLibNickname().wx_str() for f in b2.GetFootprints()})
with open(d + "/fp-lib-table", "w") as t:
    t.write("(fp_lib_table\n  (version 7)\n")
    for l in libs:
        uri = "${KIPRJMOD}/P1meter.pretty" if l == "P1meter" else "${KICAD7_FOOTPRINT_DIR}/%s.pretty" % l
        t.write('  (lib (name "%s")(type "KiCad")(uri "%s")(options "")(descr ""))\n' % (l, uri))
    t.write(")\n")
with open(d + "/" + base + ".kicad_pro", "w") as t:
    json.dump({"board": {"design_settings": {"defaults": {}}}, "meta": {"filename": base + ".kicad_pro", "version": 1},
               "net_settings": {"classes": [{"name": "Default", "clearance": 0.2, "track_width": 0.3,
                                "via_diameter": 0.7, "via_drill": 0.35}], "meta": {"version": 3}}}, t, indent=2)
print("saved", OUT)
