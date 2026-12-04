"""Gera as imagens do README (docs/*.png e docs/reveal.gif) com o próprio plugin.

Uso (na pasta tests, depois de compilar build/ e tests/testhost):
    python3 make_docs.py
"""
import os, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
PLUGIN = os.path.join(HERE, '..', 'build', 'libPanelCut.so')
HOST = os.path.join(HERE, 'testhost')
DOCS = os.path.join(HERE, '..', 'docs')
try:
    FONT = ImageFont.truetype('DejaVuSans.ttf', 15)
except OSError:
    FONT = ImageFont.load_default()
ENV = dict(os.environ, EGL_PLATFORM='surfaceless')

# índices dos parâmetros
SHAPE, COUNT, HEIGHT, HVAR, SEED, WIDTH, GAP, ALIGN, ROUND, SOFT, FIT = range(11)
REVEAL, ORDER, STYLE, STAGGER, WOBBLE, SPEED, OUTLINE = range(11, 18)
OC_H, OC_S, OC_B, OC_A, BG, DIM, CROUND, CBOX = range(18, 26)


def render(params, w=640, h=360):
    src = Image.open(os.path.join(HERE, 'input_docs.png')).convert('RGBA').resize((w, h))
    open('/tmp/doc_in.rgba', 'wb').write(np.flipud(np.array(src)).tobytes())
    args = [HOST, PLUGIN, '/tmp/doc_in.rgba', str(w), str(h), '/tmp/doc_out.rgba']
    args += [f'{k}={v}' for k, v in params.items()]
    subprocess.run(args, env=ENV, check=True)
    a = np.frombuffer(open('/tmp/doc_out.rgba', 'rb').read(), np.uint8).reshape(h, w, 4)
    im = Image.fromarray(np.flipud(a).copy(), 'RGBA')
    chk = Image.new('RGBA', (w, h), (45, 45, 45, 255))
    d = ImageDraw.Draw(chk)
    for y in range(0, h, 16):
        for x in range(0, w, 16):
            if (x // 16 + y // 16) % 2:
                d.rectangle([x, y, x + 15, y + 15], fill=(70, 70, 70, 255))
    return Image.alpha_composite(chk, im)


def sheet(cases, out, cols=3, w=640, h=360):
    tiles = []
    for name, p in cases:
        im = render(p, w, h)
        t = Image.new('RGBA', (w, h + 26), (13, 17, 23, 255))
        t.paste(im, (0, 26))
        ImageDraw.Draw(t).text((8, 4), name, font=FONT, fill=(230, 237, 243, 255))
        tiles.append(t)
    rows = (len(tiles) + cols - 1) // cols
    pad = 8
    s = Image.new('RGBA', (cols * w + (cols + 1) * pad, rows * (h + 26) + (rows + 1) * pad), (13, 17, 23, 255))
    for i, t in enumerate(tiles):
        s.paste(t, (pad + (i % cols) * (w + pad), pad + (i // cols) * (h + 26 + pad)))
    s.convert('RGB').save(os.path.join(DOCS, out), optimize=True)


def gif(out, base, frames=36, hold=10, w=560, h=315):
    imgs = []
    seq = [i / (frames - 1) for i in range(frames)]
    seq = seq + [1.0] * hold + seq[::-1] + [0.0] * (hold // 2)
    for r in seq:
        p = dict(base)
        p[REVEAL] = r
        imgs.append(render(p, w, h).convert('RGB').quantize(colors=128, method=Image.Quantize.MEDIANCUT))
    imgs[0].save(os.path.join(DOCS, out), save_all=True, append_images=imgs[1:], duration=50, loop=0, optimize=True)


if __name__ == '__main__':
    sheet([
        ('Arch', {SHAPE: 0}),
        ('Rect (Roundness 0.3)', {SHAPE: 1, ROUND: 0.3}),
        ('Ellipse', {SHAPE: 2}),
        ('Diamond', {SHAPE: 3, COUNT: 7}),
        ('Triangle', {SHAPE: 4, COUNT: 7}),
        ('Circle', {SHAPE: 5, COUNT: 7, HEIGHT: 0.5, HVAR: 0.8}),
    ], 'shapes.png')

    sheet([
        ('Fit: Continuous', {FIT: 0, HVAR: 0.6}),
        ('Fit: Per Panel', {FIT: 1, COUNT: 4, HEIGHT: 0.7, HVAR: 0, ALIGN: 1, GAP: 0.1, SHAPE: 1, ROUND: 0.15}),
        ('Fit: Slice', {FIT: 2, COUNT: 10, GAP: 0.15}),
    ], 'fit.png')

    sheet([
        ('Outline (moldura LED)', {SHAPE: 1, COUNT: 8, GAP: 0.1, OUTLINE: 0.12, OC_H: 0.55, OC_S: 1, OC_B: 1, OC_A: 1}),
        ('Background: Transparent', {BG: 1, COUNT: 6}),
        ('Background: Dimmed', {BG: 2, DIM: 0.3, COUNT: 6, ALIGN: 1, HEIGHT: 0.7}),
    ], 'look.png')

    sheet([
        ('Circle Box: Square (Roundness 1)', {SHAPE: 5}),
        ('Circle Box: Square (Roundness 0.5)', {SHAPE: 5, CROUND: 0.5}),
        ('Fill Panel, Count 1: cantos arredondados', {SHAPE: 5, CBOX: 1, CROUND: 0.15, COUNT: 1, HEIGHT: 1, WIDTH: 1, GAP: 0}),
        ('Fill Panel, Roundness 1: cápsulas', {SHAPE: 5, CBOX: 1, CROUND: 1}),
    ], 'circle.png', cols=2)

    gif('reveal.gif', {SHAPE: 0, COUNT: 9, HVAR: 0.6, SEED: 4, ORDER: 2, STAGGER: 0.7,
                       OUTLINE: 0.06, OC_H: 0.0, OC_S: 0.0, OC_B: 1.0, OC_A: 0.8})
    print('ok')
