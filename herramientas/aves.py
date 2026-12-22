# Quita el fondo blanco de las ilustraciones de aves, recorta y las guarda como WebP con transparencia.
# Uso: python3 herramientas/aves.py <num 0-4> <imagen> [<num> <imagen> ...]
import sys, numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage
def limpia(ruta, sale, lado=900):
    im = Image.open(ruta).convert('RGB'); a = np.asarray(im).astype(np.float32)
    # "blancura": distancia al blanco
    d = np.sqrt(((255 - a) ** 2).sum(2))
    fondo_cand = d < 38
    # solo el blanco conectado con los bordes es fondo (el blanco dentro del ave se queda)
    lab, n = ndimage.label(fondo_cand)
    bordes = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    fondo = np.isin(lab, list(bordes))
    # huecos grandes de blanco puro encerrados (entre patas, rama...) tambien son fondo
    tam = ndimage.sum(np.ones_like(d), lab, range(1, n + 1)); med = ndimage.mean(d, lab, range(1, n + 1))
    for k in range(n):
        if k + 1 not in bordes and tam[k] > d.size * .003 and med[k] < 9: fondo |= lab == k + 1
    # borde suave: alfa segun distancia al blanco cerca del contorno
    alfa = np.where(fondo, 0, 255).astype(np.float32)
    borde = ndimage.binary_dilation(fondo, iterations=2) & ~ndimage.binary_erosion(fondo, iterations=1)
    alfa[borde] = np.clip((d[borde] - 10) / 60 * 255, 0, 255)
    # quita el halo blanco: desmultiplica el color sobre blanco
    al = alfa[..., None] / 255
    rgb = np.where(al > 0.02, (a - 255 * (1 - al)) / np.maximum(al, 0.02), a)
    out = np.dstack([np.clip(rgb, 0, 255), alfa]).astype(np.uint8)
    img = Image.fromarray(out, 'RGBA'); bb = img.getbbox(); img = img.crop(bb)
    w, h = img.size; s = lado / max(w, h)
    if s < 1: img = img.resize((round(w * s), round(h * s)), Image.LANCZOS)
    m = max(img.size); lienzo = Image.new('RGBA', (m, m), (0, 0, 0, 0)); lienzo.paste(img, ((m - img.size[0]) // 2, (m - img.size[1]) // 2))
    lienzo.save(sale, 'WEBP', quality=84, method=6)
    print(sale, lienzo.size)
args = sys.argv[1:]
for i in range(0, len(args), 2): limpia(args[i + 1], f'aves/{args[i]}.webp')
