# Gebruik: python3 render.py p1meter-v2.kicad_pcb uit.png top|bottom
# Realistische render (boven/onder) uit losse KiCad-lagen: groen soldeermasker, goud pads, witte opdruk.
import subprocess, sys, re, os, tempfile
B, OUT, side = sys.argv[1], sys.argv[2], sys.argv[3]
T = tempfile.mkdtemp()
pre = "F" if side == "top" else "B"
layers = [("Edge.Cuts", "#0f4d2a"), (f"{pre}.Cu", "#2d8a4e"), (f"{pre}.Mask", "#d9b44a"), (f"{pre}.Silkscreen", "#f4f4f0")]
svgs = []
for L, col in layers:
    f = f"{T}/{L}.svg"
    extra = ["--drill-shape-opt", "2"] if L.endswith("Mask") else []
    subprocess.run(["kicad-cli", "pcb", "export", "svg", "--layers", L, "--exclude-drawing-sheet", "--black-and-white",
                    "--page-size-mode", "2"] + (["--mirror"] if side == "bottom" else []) + extra + ["-o", f, B],
                   check=True, capture_output=True)
    s = open(f).read()
    s = re.sub(r'#000000', col, s); s = re.sub(r'#FFFFFF', '#0b0b0b', s, flags=re.I)
    svgs.append(s)
# gaten (pads + via's) als overlay
import pcbnew
bd = pcbnew.LoadBoard(B)
VW = 59.1312
def X(x): return (x + 1.1) if side == "top" else VW - (x + 1.1)
holes = []
for f in bd.GetFootprints():
    for p in f.Pads():
        d = p.GetDrillSize()
        if d.x > 0:
            c = p.GetPosition(); w, h = pcbnew.ToMM(d.x), pcbnew.ToMM(d.y)
            ang = p.GetOrientation().AsDegrees()
            holes.append('<rect x="%.3f" y="%.3f" width="%.3f" height="%.3f" rx="%.3f" transform="rotate(%.1f %.3f %.3f)" fill="#151515"/>' % (
                X(pcbnew.ToMM(c.x)) - w / 2, pcbnew.ToMM(c.y) + 0.05 - h / 2, w, h, min(w, h) / 2,
                (-ang if side == "top" else ang), X(pcbnew.ToMM(c.x)), pcbnew.ToMM(c.y) + 0.05))
for t in bd.GetTracks():
    if t.GetClass() == "PCB_VIA":
        c = t.GetPosition()
        holes.append('<circle cx="%.3f" cy="%.3f" r="%.3f" fill="#151515"/>' % (X(pcbnew.ToMM(c.x)), pcbnew.ToMM(c.y) + 0.05, pcbnew.ToMM(t.GetDrillValue()) / 2))
svgs.append('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %.4f 50.0888" width="%.4fmm" height="50.0888mm">%s</svg>' % (VW, VW, "".join(holes)))
# board fill: Edge.Cuts outline as filled shape via CSS
html = '<html><body style="margin:0;background:#ffffff"><div id=w style="position:relative;display:inline-block">'
for i, s in enumerate(svgs):
    st = "position:absolute;left:0;top:0;" if i else "position:relative;"
    if i == 0:
        x0 = 1.1 if side == "top" else 59.1312 - 1.1 - 52
        s = re.sub(r'(<svg[^>]*>)', r'\1<rect x="%.4f" y="0.05" width="52" height="50" rx="2" fill="#1d6b3a"/>' % x0, s, count=1)
    html += f'<div style="{st}">{s}</div>'
html += '</div></body></html>'
open(f"{T}/r.html", "w").write(html)
js = f"""
const {{chromium}}=require('playwright');(async()=>{{const b=await chromium.launch();const p=await b.newPage({{deviceScaleFactor:1}});
await p.goto('file://{T}/r.html');
await p.$$eval('svg',ns=>ns.forEach(n=>{{n.setAttribute('width','1100');n.removeAttribute('height')}}));
const e=await p.$('#w');await e.screenshot({{path:'{OUT}'}});await b.close()}})()"""
open(f"{T}/r.js", "w").write(js)
subprocess.run(["node", f"{T}/r.js"], check=True)
print(T)
