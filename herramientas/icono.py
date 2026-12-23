# Hace el icono de la app: cielo mistico con flor de la vida dorada y el Clarin cantando.
# Con el argumento 'canto' hace el de Ave Canto: el canto real del Quetzal dibujado en circulo, con el Quetzal al centro.
import math, random, sys, subprocess
CANTO = len(sys.argv) > 1 and sys.argv[1] == 'canto'
from PIL import Image, ImageDraw, ImageFilter
S = 1024; ORO = (244, 210, 122)
def fondo():
    im = Image.new('RGB', (S, S), (18, 12, 38)); px = im.load()
    for y in range(S):
        for x in range(S):
            d = math.hypot(x - S * .5, y - S * .46) / (S * .72); t = max(0, 1 - d)
            px[x, y] = (int(18 + 70 * t * t), int(12 + 38 * t * t), int(38 + 90 * t * t))
    capa = Image.new('RGBA', (S, S), (0, 0, 0, 0)); g = ImageDraw.Draw(capa); c = S / 2; r = S * .13
    centros = [(0, 0)] + [(math.cos(k * math.pi / 3) * r, math.sin(k * math.pi / 3) * r) for k in range(6)]
    centros += [(math.cos(k * math.pi / 3) * r * 2, math.sin(k * math.pi / 3) * r * 2) for k in range(6)]
    centros += [(math.cos(k * math.pi / 3 + math.pi / 6) * r * math.sqrt(3), math.sin(k * math.pi / 3 + math.pi / 6) * r * math.sqrt(3)) for k in range(6)]
    for (dx, dy) in centros: g.ellipse([c + dx - r, c + dy - r, c + dx + r, c + dy + r], outline=ORO + (120,), width=5)
    for rr, a in [(r * 3, 200), (r * 3.25, 140), (S * .48, 90)]: g.ellipse([c - rr, c - rr, c + rr, c + rr], outline=ORO + (a,), width=6)
    for k in range(24):
        a = k * math.pi / 12; rr = S * .455; g.ellipse([c + math.cos(a) * rr - 7, c + math.sin(a) * rr - 7, c + math.cos(a) * rr + 7, c + math.sin(a) * rr + 7], fill=ORO + (220,))
    random.seed(3)
    for _ in range(90):
        x, y, s = random.random() * S, random.random() * S, random.choice([2, 2, 3, 4]); g.ellipse([x - s, y - s, x + s, y + s], fill=(255, 246, 220, random.randint(90, 230)))
    brillo = capa.filter(ImageFilter.GaussianBlur(10)); im = im.convert('RGBA'); im.alpha_composite(brillo); im.alpha_composite(capa)
    return im
def fondoCanto():
    im = Image.new('RGB', (S, S)); px = im.load()
    for y in range(S):
        for x in range(S):
            d = math.hypot(x - S * .5, y - S * .5) / (S * .72); t = max(0, 1 - d)
            px[x, y] = (int(6 + 20 * t * t), int(26 + 70 * t * t), int(34 + 66 * t * t))
    # el canto del Quetzal: su energia real, momento a momento, dibujada como rayos alrededor
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', 'cantos/1-quetzal.mp3', '-f', 's16le', '-ac', '1', '-ar', '8000', '-'], capture_output=True).stdout
    import array; a = array.array('h', raw); n = 144; tr = len(a) // n
    env = [math.sqrt(sum(v * v for v in a[k * tr:(k + 1) * tr:4]) / max(1, tr // 4)) for k in range(n)]; mx = max(env) or 1
    capa = Image.new('RGBA', (S, S), (0, 0, 0, 0)); g = ImageDraw.Draw(capa); c = S / 2; r0 = S * .3
    for k, e in enumerate(env):
        a0 = k / n * 2 * math.pi - math.pi / 2; L = S * .025 + (e / mx) ** .7 * S * .17
        x0, y0 = c + math.cos(a0) * r0, c + math.sin(a0) * r0; x1, y1 = c + math.cos(a0) * (r0 + L), c + math.sin(a0) * (r0 + L)
        g.line([x0, y0, x1, y1], fill=ORO + (235,), width=9)
    for rr, al in [(r0 - 14, 170), (S * .49, 80)]: g.ellipse([c - rr, c - rr, c + rr, c + rr], outline=ORO + (al,), width=5)
    random.seed(5)
    for _ in range(70):
        x, y, s = random.random() * S, random.random() * S, random.choice([2, 2, 3]); g.ellipse([x - s, y - s, x + s, y + s], fill=(255, 246, 220, random.randint(80, 200)))
    brillo = capa.filter(ImageFilter.GaussianBlur(12)); im = im.convert('RGBA'); im.alpha_composite(brillo); im.alpha_composite(capa)
    return im
def frente():
    ave = Image.open('aves/0.webp' if CANTO else 'aves/2.webp').convert('RGBA'); bb = ave.getbbox(); ave = ave.crop(bb)
    lado = int(S * (.5 if CANTO else .66))  # zona segura del icono adaptable (66 de 108)
    w, h = ave.size; k = lado / max(w, h); ave = ave.resize((int(w * k), int(h * k)), Image.LANCZOS)
    im = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    aura = Image.new('RGBA', (S, S), (0, 0, 0, 0)); m = ave.split()[3].point(lambda v: 180 if v > 40 else 0)
    oro = Image.new('RGBA', ave.size, ORO + (255,)); oro.putalpha(m); aura.paste(oro, ((S - ave.size[0]) // 2, (S - ave.size[1]) // 2), oro)
    aura = aura.filter(ImageFilter.GaussianBlur(14)); im.alpha_composite(aura); im.alpha_composite(ave, ((S - ave.size[0]) // 2, (S - ave.size[1]) // 2))
    return im
f, b = frente(), (fondoCanto() if CANTO else fondo())
base = 'android/app/src/canto/res/' if CANTO else 'android/app/src/main/res/'
import os
for nombre, k in [('mdpi', 1), ('hdpi', 1.5), ('xhdpi', 2), ('xxhdpi', 3), ('xxxhdpi', 4)]:
    d = base + 'mipmap-' + nombre; os.makedirs(d, exist_ok=True); n = int(108 * k)
    f.resize((n, n), Image.LANCZOS).save(d + '/icono_frente.png'); b.resize((n, n), Image.LANCZOS).convert('RGB').save(d + '/icono_fondo.png')
    # icono clasico (Android 7 y antes): circulo con todo junto
    m = int(48 * k); todo = b.copy(); todo.alpha_composite(f); todo = todo.crop((int(S * .14), int(S * .14), int(S * .86), int(S * .86))).resize((m, m), Image.LANCZOS)
    mask = Image.new('L', (m, m), 0); ImageDraw.Draw(mask).ellipse([0, 0, m - 1, m - 1], fill=255); todo.putalpha(mask); todo.save(d + '/icono.png')
vista = b.copy(); vista.alpha_composite(f); (None if CANTO else vista.convert('RGB').resize((512, 512), Image.LANCZOS).save('tienda/icono-512.png')); vista.save('/tmp/icono-' + ('canto' if CANTO else 'aves') + '.png')
print('ok')
