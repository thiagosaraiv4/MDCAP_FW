# Gera os bitmaps A8 de HM_BL/Application/App/gui/lucide.c. Veio de C:/dev/icons
# para o repositorio em 31/10/2026 (AUD-CORE-APP-055), com o caminho relativo ao
# script. Pede svglib, reportlab, Pillow e PyMuPDF.
import os
from svglib.svglib import svg2rlg
from reportlab.graphics import renderPDF
from PIL import Image
import fitz, io

HEAD = ("<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24' viewBox='0 0 24 24' "
        "fill='none' stroke='#000000' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'>")
ICONS = {
 "info":   "<circle cx='12' cy='12' r='10'/><path d='M12 16v-4'/><path d='M12 8h.01'/>",
 "flag":   "<path d='M4 15s1-1 4-1 5 2 8 2 4-1 4-1V3s-1 1-4 1-5-2-8-2-4 1-4 1z'/><line x1='4' y1='22' x2='4' y2='15'/>",
 "square": "<rect x='6' y='6' width='12' height='12' rx='1'/>",
 "save":   "<path d='M19 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h11l5 5v11a2 2 0 0 1-2 2z'/><polyline points='17 21 17 13 7 13 7 21'/><polyline points='7 3 7 8 15 8'/>",
}
SIZE = 18
AQUI = os.path.dirname(os.path.abspath(__file__))
out = []
for name, body in ICONS.items():
    p = os.path.join(AQUI, f"{name}.svg")
    open(p, "w", encoding="utf-8").write(HEAD + body + "</svg>")
    d = svg2rlg(p)
    pdf = renderPDF.drawToString(d)
    doc = fitz.open(stream=pdf, filetype="pdf")
    # rasteriza bem grande e reduz: e daqui que vem o anti-aliasing
    pix = doc[0].get_pixmap(dpi=1200, alpha=False)
    img = Image.open(io.BytesIO(pix.tobytes("png"))).convert("L")
    bbox = Image.eval(img, lambda v: 255 - v).getbbox()
    img = img.crop(bbox).resize((SIZE, SIZE), Image.LANCZOS)
    # traco preto sobre branco -> alfa
    a = Image.eval(img, lambda v: 255 - v)
    out.append((name, list(a.getdata())))
    print(f"{name:8} traco em {sum(1 for v in a.getdata() if v>8):3d} de {SIZE*SIZE} px")

with open(r"C:\dev\icons\icons.inc", "w") as f:
    for name, data in out:
        f.write(f"static const uint8_t map_{name}[{SIZE*SIZE}] = {{\n")
        for r in range(SIZE):
            f.write("    " + ",".join(f"0x{v:02x}" for v in data[r*SIZE:(r+1)*SIZE]) + ",\n")
        f.write("};\n\n")
print("ok")
