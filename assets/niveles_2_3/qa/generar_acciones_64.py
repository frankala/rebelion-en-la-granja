"""Construye atlases transparentes 8x8 de acciones, 64 cuadros cronológicos por hoja.

Los dibujos de origen se conservan en animaciones/ y _ARCHIVO_NO_RUNTIME/.
Cada atlas mantiene un pie anclado y tamaño de personaje constante. El movimiento
intermedio combina poses de origen y desplazamientos pequeños; no inventa 64 dibujos
independientes de anatomía. Revisar reels antes de conectar estados en el juego.
"""
from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageEnhance, ImageOps

ROOT = Path(__file__).resolve().parents[1]
ANIM = ROOT.parent / "animaciones"
BASE = ROOT / "sprites/acciones_64"
ARCHIVE = ROOT.parents[2] / "_ARCHIVO_NO_RUNTIME"
SOURCES = ARCHIVE / "fuentes_acciones_niveles_2_3"
CELL = 256
FRAMES = 64
SHEET = 8

ACTORS = {
    "boxer": ["abrir_porton", "lanzar_herradura", "embestida", "derribar_escolta", "recibir_disparo", "caida_final"],
    "bola_de_nieve": ["dibujar_molino", "sigilo", "embestida", "carga_herradura", "recibir_golpe", "victoria"],
    "napoleon": ["caminar_n3", "acusar", "ordenar_perros", "embestida", "tomar_escopeta", "caminar_armado", "disparar_escopeta", "recargar", "recibir_golpe", "derrota"],
    "jones": ["caminar", "tomar_escopeta", "apuntar_disparar", "recargar", "recibir_golpe", "huir"],
    "humano_botella": ["caminar", "preparar_botella", "lanzar_botella", "recibir_golpe", "retirada"],
    "humano_horca": ["caminar", "advertir", "estocada", "recibir_golpe", "retirada"],
    "humano_llaves": ["caminar", "proteger_llaves", "entregar_llaves", "recibir_golpe", "retirada"],
    "perro_guardian": ["alerta", "perseguir", "embestida", "recibir_golpe", "retirada"],
    "escolta_rojo": ["caminar", "apuntar_disparar", "recibir_golpe", "caer"],
    "escolta_azul": ["caminar", "apuntar_disparar", "recibir_golpe", "caer"],
    "cuervo": ["volar", "distraer"],
    "rata": ["abrir_pestillo"],
    "vaca": ["salir_corral", "celebrar"],
    "oveja": ["salir_corral", "celebrar"],
    "gallina": ["salir_corral", "celebrar"],
}
EFFECTS = ["herradura_proyectil", "botella_vuelo", "botella_rotura", "perdigones", "polvo_embestida"]

ANIMAL_ATLAS = {
    "boxer": ANIM / "boxer_8x8.png",
    "bola_de_nieve": ANIM / "bola_de_nieve_8x8.png",
    "napoleon": ANIM / "napoleon_8x8.png",
    "perro_guardian": ROOT / "sprites/perro_guardian_adulto_8x8.png",
    "escolta_rojo": ANIM / "cerdo_8x8.png",
    "escolta_azul": ANIM / "cerdo_8x8.png",
    "rata": ANIM / "rata_dorada_8x8.png",
    "vaca": ANIM / "vaca_8x8.png",
    "oveja": ANIM / "oveja_8x8.png",
    "gallina": ANIM / "gallina_8x8.png",
}
ILLUSTRATIONS = {
    "jones": ["jones_sin_escopeta.png", "jones_toma_escopeta.png", "jones_escopeta_baja.png"],
    "humano_botella": ["humano_botella_prepara.png", "humano_botella_caminar_b.png", "humano_botella_suelta.png"],
    "humano_horca": ["humano_horca_prepara.png", "humano_horca_caminar_b.png", "humano_horca_estocada.png"],
    "humano_llaves": ["humano_llaves_neutro.png", "humano_llaves_proteger.png", "humano_llaves_entrega.png", "humano_llaves_sin_llaves.png"],
    "napoleon_escopeta": ["napoleon_toma_escopeta.png", "napoleon_con_escopeta.png"],
    "napoleon_derrotado": ["napoleon_tropieza.png", "napoleon_derrotado.png"],
    "napoleon_n3": ["napoleon_n3_sin_escopeta.png", "napoleon_n3_caminar.png", "napoleon_n3_embestida.png"],
    "napoleon_armado": ["napoleon_con_escopeta.png", "napoleon_n3_caminar_armado.png"],
    "escolta_caido": ["escolta_tropieza.png", "escolta_caido.png"],
    "cuervo": ["cuervo_vuelo_arriba.png", "cuervo_vuelo_medio.png", "cuervo_vuelo_abajo.png"],
}
ORIGINAL_ACTIONS = {
    ("boxer", "caida_final"): ARCHIVE / "acciones_4x4_fuente/boxer_caida_4x4_16.png",
    ("bola_de_nieve", "embestida"): ARCHIVE / "acciones_4x4_fuente/bola_de_nieve_embestida_4x4_16.png",
}


def alpha_bbox(im: Image.Image) -> tuple[int, int, int, int]:
    # Ignora halos casi invisibles de los originales generados.
    a = im.convert("RGBA").getchannel("A").point(lambda x: 255 if x >= 24 else 0)
    return a.getbbox() or (0, 0, im.width, im.height)


def load_illustrations(key: str) -> list[Image.Image]:
    return [Image.open((SOURCES / name).resolve()).convert("RGBA") for name in ILLUSTRATIONS[key]]


def load_atlas_side(key: str) -> list[Image.Image]:
    im = Image.open(ANIMAL_ATLAS[key]).convert("RGBA")
    cell = im.width // 8
    return [im.crop(((i % 8) * cell, (6 + i // 8) * cell,
                     (i % 8 + 1) * cell, (7 + i // 8) * cell)) for i in range(16)]


def load_original_action(path: Path) -> list[Image.Image]:
    im = Image.open(path).convert("RGBA")
    cell = im.width // 4
    return [im.crop(((i % 4) * cell, (i // 4) * cell,
                     (i % 4 + 1) * cell, (i // 4 + 1) * cell)) for i in range(16)]


def normalize(images: list[Image.Image], *, max_w: int = 216, max_h: int = 216,
              foot_y: int = 235) -> list[Image.Image]:
    boxes = [alpha_bbox(im) for im in images]
    max_width = max(b[2] - b[0] for b in boxes)
    max_height = max(b[3] - b[1] for b in boxes)
    scale = min(max_w / max_width, max_h / max_height)
    result = []
    for im, box in zip(images, boxes):
        cut = im.crop(box)
        w, h = max(1, round(cut.width * scale)), max(1, round(cut.height * scale))
        cut = cut.resize((w, h), Image.Resampling.LANCZOS)
        frame = Image.new("RGBA", (CELL, CELL))
        frame.alpha_composite(cut, ((CELL - w) // 2, foot_y - h))
        result.append(frame)
    return result


def source_poses(actor: str, action: str) -> list[Image.Image]:
    if (actor, action) in ORIGINAL_ACTIONS:
        return normalize(load_original_action(ORIGINAL_ACTIONS[(actor, action)]), max_w=213, max_h=210)
    if actor == "cuervo":
        return normalize(load_illustrations("cuervo"), max_w=195, max_h=185, foot_y=213)
    if actor == "napoleon" and action == "derrota":
        normal=normalize([load_illustrations("napoleon_escopeta")[1]],max_w=211,max_h=205)[0]
        stumble,down=[normalize([x],max_w=211,max_h=205)[0] for x in load_illustrations("napoleon_derrotado")]
        return [normal,stumble,down]
    if actor in ("escolta_rojo","escolta_azul") and action == "caer":
        normal=normalize([load_atlas_side(actor)[3]],max_w=211,max_h=205)[0]
        stumble,down=[normalize([x],max_w=211,max_h=205)[0] for x in load_illustrations("escolta_caido")]
        # Las ilustraciones de caída son más cálidas que el atlas base; igualar pelaje.
        stumble=ImageEnhance.Color(stumble).enhance(.28)
        down=ImageEnhance.Color(down).enhance(.28)
        return [normal,stumble,down]
    if actor in ("jones", "humano_botella", "humano_horca", "humano_llaves"):
        return normalize(load_illustrations(actor), max_w=215, max_h=215)
    if actor == "napoleon" and action in ("tomar_escopeta", "disparar_escopeta", "recargar"):
        bare = normalize([load_illustrations("napoleon_n3")[0]], max_w=207, max_h=202)[0]
        middle, armed = normalize(load_illustrations("napoleon_escopeta"), max_w=217, max_h=195)
        return [bare, middle, armed]
    if actor == "napoleon" and action == "caminar_armado":
        return normalize(load_illustrations("napoleon_armado"), max_w=217, max_h=195)
    if actor == "napoleon":
        return normalize(load_illustrations("napoleon_n3"), max_w=215, max_h=205)
    return normalize(load_atlas_side(actor), max_w=214, max_h=212)


def smooth(x: float) -> float:
    x = max(0.0, min(1.0, x))
    return x * x * (3 - 2 * x)


def blend(a: Image.Image, b: Image.Image, amount: float) -> Image.Image:
    return Image.blend(a, b, smooth(amount))


def staged_pair(poses: list[Image.Image], t: float, attack_index: int = 1) -> Image.Image:
    a = poses[0]
    b = poses[min(attack_index, len(poses) - 1)]
    return b if .40 <= t < .77 else a


def sample_action16(poses: list[Image.Image], t: float) -> Image.Image:
    # Conservar silueta de cada pose: una disolución provoca cuerpos fantasmas.
    return poses[min(15, round(t * 15))]


def animal_pose(poses: list[Image.Image], t: float, action: str) -> Image.Image:
    if len(poses) == 16:
        if action in ("perseguir", "caminar", "salir_corral", "embestida", "derribar_escolta"):
            x = (t * 15) % 15
            i = int(x)
            return blend(poses[i], poses[i + 1], x - i)
        ix = 2 if t < .22 else 4 if t < .6 else 6
        return poses[ix]
    return poses[0]


def move(im: Image.Image, dx: float, dy: float, angle: float = 0) -> Image.Image:
    if angle:
        im = im.rotate(angle, resample=Image.Resampling.BICUBIC,
                       center=(128, 176), expand=False)
    canvas = Image.new("RGBA", (CELL, CELL))
    canvas.alpha_composite(im, (round(dx), round(dy)))
    return canvas


def tint_damage(im: Image.Image, strength: float) -> Image.Image:
    if strength <= 0: return im
    color = Image.new("RGBA", im.size, (255, 83, 60, 0))
    color.putalpha(im.getchannel("A").point(lambda x: round(x * min(.42, strength))))
    return Image.alpha_composite(im, color)


def horseshoe(d: ImageDraw.ImageDraw, x: int, y: int, radius: int = 11, fill=(218, 195, 125, 255)) -> None:
    d.arc((x - radius, y - radius, x + radius, y + radius), 15, 165, fill=fill, width=5)
    d.ellipse((x - radius + 2, y + 2, x - radius + 6, y + 7), fill=fill)
    d.ellipse((x + radius - 6, y + 2, x + radius - 2, y + 7), fill=fill)


def muzzle(d: ImageDraw.ImageDraw, t: float, x: int = 220, y: int = 150) -> None:
    strength = max(0, 1 - abs(t - .58) / .045)
    if strength <= 0: return
    r = round(7 + 10 * strength)
    d.ellipse((x-r, y-r, x+r, y+r), fill=(255, 226, 133, round(225 * strength)))
    for vx, vy in [(18,0), (12,-12), (12,12), (0,-17), (0,17)]:
        d.line((x,y,x+vx,y+vy), fill=(255,247,197,round(220*strength)), width=3)


def smoke(d: ImageDraw.ImageDraw, t: float, x: int = 221, y: int = 151) -> None:
    if not .61 <= t <= .9: return
    amount = (t-.61)/.29
    for k in range(3):
        r = round(5+amount*8+k*3)
        d.ellipse((x+k*6-r, y-amount*24-k*7-r, x+k*6+r, y-amount*24-k*7+r),
                  fill=(150,154,157,round(95*(1-amount))))


def render_actor(actor: str, action: str, frame: int, poses: list[Image.Image]) -> Image.Image:
    t = frame / 63
    cycle = math.sin(2 * math.pi * (2 * t if action in ("caminar", "caminar_n3", "caminar_armado", "perseguir", "salir_corral") else t))
    hit = action in ("recibir_disparo", "recibir_golpe")
    armed = actor in ("jones", "napoleon", "escolta_rojo", "escolta_azul")
    if (actor, action) in ORIGINAL_ACTIONS:
        base = sample_action16(poses, t)
    elif actor == "cuervo":
        quarter = int((t * 16) % 4)
        base = poses[(0,1,2,1)[quarter]]
    elif actor == "humano_botella" and action == "caminar":
        base = blend(poses[0], poses[1], (1-math.cos(2*math.pi*2*t))/2)
    elif actor == "humano_botella" and action == "lanzar_botella":
        base = staged_pair([poses[0], poses[2]], t)
    elif actor == "humano_horca" and action == "caminar":
        base = blend(poses[0], poses[1], (1-math.cos(2*math.pi*2*t))/2)
    elif actor == "humano_horca" and action == "estocada":
        base = staged_pair([poses[0], poses[2]], t)
    elif actor == "humano_llaves" and action == "caminar":
        base = poses[0] if math.cos(4*math.pi*t) >= 0 else poses[1]
    elif actor == "humano_llaves" and action == "proteger_llaves":
        base = staged_pair(poses, t)
    elif actor == "humano_llaves" and action == "entregar_llaves":
        base = poses[1] if t < .30 else poses[2] if t < .68 else poses[3]
    elif actor == "napoleon" and action == "caminar_n3":
        base = poses[0] if math.cos(4*math.pi*t) >= 0 else poses[1]
    elif actor == "napoleon" and action == "caminar_armado":
        base = poses[0] if math.cos(4*math.pi*t) >= 0 else poses[1]
    elif actor == "napoleon" and action == "embestida":
        base = poses[2] if .26 <= t < .75 else poses[0]
    elif actor == "jones" and action == "tomar_escopeta":
        if t < .28: base = poses[0]
        elif t < .34: base = blend(poses[0],poses[1],(t-.28)/.06)
        elif t < .60: base = poses[1]
        elif t < .67: base = blend(poses[1],poses[2],(t-.60)/.07)
        else: base = poses[2]
    elif actor == "jones":
        base = poses[2] if action in ("apuntar_disparar", "recargar") else poses[0]
    elif actor == "napoleon" and action in ("tomar_escopeta", "disparar_escopeta", "recargar"):
        if action == "tomar_escopeta":
            base = poses[0] if t < .32 else poses[1] if t < .64 else poses[2]
        else: base = poses[2]
    elif action in ("derrota","caer") and actor in ("napoleon","escolta_rojo","escolta_azul"):
        if t < .30: base=poses[0]
        elif t < .34: base=blend(poses[0],poses[1],(t-.30)/.04)
        elif t < .50: base=poses[1]
        elif t < .54: base=blend(poses[1],poses[2],(t-.50)/.04)
        else: base=poses[2]
    else:
        base = animal_pose(poses, t, action)

    dx, dy, angle = 0.0, 0.0, 0.0
    if action in ("caminar", "caminar_n3", "caminar_armado", "perseguir", "salir_corral"):
        dx = 2.5 * math.sin(4*math.pi*t)
        dy = -3.0 * abs(cycle)
        angle = 1.5 * cycle
    elif action in ("embestida", "derribar_escolta", "estocada", "carga_herradura"):
        dx = -7 + 17*smooth((t-.18)/.50) - 10*smooth((t-.72)/.26)
        dy = -3*math.sin(math.pi*t)
        angle = -3*math.sin(math.pi*t)
    elif action in ("lanzar_herradura", "lanzar_botella", "preparar_botella"):
        dx = -5 + 10*smooth((t-.33)/.20) - 5*smooth((t-.72)/.25) + 1.3*math.sin(2*math.pi*t)
        dy = -1.2*math.sin(4*math.pi*t)
        angle = -3+6*smooth((t-.35)/.18)-3*smooth((t-.73)/.2) + .8*math.sin(2*math.pi*t)
    elif action in ("apuntar_disparar", "disparar_escopeta", "recargar"):
        dx = (-5*max(0, 1-abs(t-.60)/.09) if action != "recargar" else 0) + 1.2*math.sin(2*math.pi*t)
        angle = (-2*max(0,1-abs(t-.59)/.10) if action != "recargar" else 2*math.sin(math.pi*t)) + .7*math.sin(2*math.pi*t)
        dy = -2*math.sin(math.pi*t)+.9*math.sin(6*math.pi*t)
    elif hit:
        dx = -9*math.sin(math.pi*min(1,t*1.5))
        angle = 4*math.sin(math.pi*t)
    elif action in ("derrota", "caer", "retirada", "huir"):
        dx = -10*smooth(t)+.4*t
        dy = 2*smooth(t) if actor in ("napoleon","escolta_rojo","escolta_azul") else 6*smooth(t)
        angle = 0 if actor in ("napoleon","escolta_rojo","escolta_azul") else (-10*smooth(t) if action in ("derrota", "caer") else 2*math.sin(math.pi*t))
    elif action == "sigilo":
        dx = 3*math.sin(2*math.pi*t)
        dy = 7 + 2*math.sin(4*math.pi*t)
        angle = -2*math.sin(2*math.pi*t)
    elif action in ("celebrar", "victoria", "distraer", "volar"):
        dy = -4*math.sin(2*math.pi*(2 if actor=="cuervo" else 1)*t)
        angle = 2*math.sin(2*math.pi*t)
    else:
        dx = 2*math.sin(2*math.pi*t)
        dy = -2*math.sin(2*math.pi*t)
        angle = 1.5*math.sin(2*math.pi*t)

    im = move(base, dx, dy, angle)
    if hit:
        im = tint_damage(im, .32*max(0, math.sin(math.pi*min(1,t*1.7))))
    d = ImageDraw.Draw(im, "RGBA")

    if actor in ("escolta_rojo", "escolta_azul"):
        color = (166,47,49,220) if actor == "escolta_rojo" else (54,96,153,220)
        band_y=(183 if t>.54 else 153 if t>.34 else 130) if action=="caer" else 130
        d.rounded_rectangle((105,band_y,129,band_y+15), radius=5, fill=color, outline=(235,212,150,210), width=2)
    if action == "lanzar_herradura":
        if t < .51: horseshoe(d, 186+round(7*smooth(t/.5)), 186-round(8*math.sin(math.pi*t)))
        elif t < .76: horseshoe(d, min(239,198+round(140*(t-.51))), 178-round(12*(t-.51)))
    if action == "carga_herradura":
        horseshoe(d, 167, 188, 12)
        if .42 < t < .80:
            r=round(15+18*(t-.42)/.38)
            d.arc((165-r,179-r,165+r,179+r),205,335,fill=(223,184,105,round(180*(1-(t-.42)/.38))),width=4)
    if action == "abrir_porton":
        d.line((210,155,241,148), fill=(105,78,48,210),width=7)
        d.ellipse((204,149,215,160),fill=(184,150,78,255))
    if action == "dibujar_molino":
        d.polygon([(177,159),(224,154),(231,190),(185,194)],fill=(227,216,183,240),outline=(112,95,72,230))
        d.line((198,161,206,185),fill=(92,78,60,220),width=2)
        d.line((189,175,214,169),fill=(92,78,60,220),width=2)
    if action == "abrir_pestillo":
        d.rounded_rectangle((202,150,234,179),radius=4,fill=(109,81,48,230),outline=(189,155,92,255),width=3)
        d.line((211,157,228-round(10*smooth(t)),164),fill=(221,200,124,255),width=4)
    if action in ("acusar", "ordenar_perros", "alerta", "advertir") and .25<t<.75:
        a=round(180*math.sin(math.pi*(t-.25)/.5))
        d.line((194,78,197,54),fill=(240,189,104,a),width=5)
        d.ellipse((194,44,201,51),fill=(240,189,104,a))
    if action in ("apuntar_disparar", "disparar_escopeta"):
        if actor in ("escolta_rojo", "escolta_azul"):
            d.line((170,204,231,191),fill=(73,68,57,255),width=8)
            d.line((180,199,231,188),fill=(166,151,118,255),width=3)
            muzzle(d,t,229,190)
            smoke(d,t,204,188)
        elif actor == "napoleon":
            muzzle(d,t,225,219)
            smoke(d,t,201,211)
        else:
            muzzle(d,t,221,179)
            smoke(d,t,198,176)
    if action == "recargar" and .30<t<.75:
        d.ellipse((205,174+round(35*(t-.3)),213,182+round(35*(t-.3))),fill=(207,163,74,255))
    if action == "lanzar_botella" and .47<t<.75:
        x=min(243,182+round(160*(t-.47)))
        y=170-round(22*math.sin(math.pi*(t-.47)/.28))
        d.rounded_rectangle((x-4,y-10,x+5,y+10),radius=2,fill=(117,158,146,195),outline=(221,228,191,200),width=2)
    if action == "preparar_botella" and .25<t<.8:
        d.arc((167,148,215,197),205,335,fill=(216,186,126,round(150*math.sin(math.pi*(t-.25)/.55))),width=3)
    if action in ("embestida", "derribar_escolta", "estocada") and .38<t<.72:
        for k in range(3):
            y=176+10*k
            d.line((13+8*k,y,37+8*k,y-2),fill=(230,211,172,round(130*math.sin(math.pi*(t-.38)/.34))),width=3)
    return im


def save_sheet(frames: list[Image.Image], path: Path) -> dict:
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet=Image.new("RGBA",(CELL*SHEET,CELL*SHEET))
    hashes=[];margins=[]
    for index,im in enumerate(frames):
        sheet.alpha_composite(im,((index%SHEET)*CELL,(index//SHEET)*CELL))
        hashes.append(hashlib.sha1(im.tobytes()).hexdigest())
        bb=alpha_bbox(im)
        margins.append(min(bb[0],bb[1],CELL-bb[2],CELL-bb[3]))
    sheet.save(path,optimize=True)
    return {"cuadros":len(frames),"cuadros_distintos":len(set(hashes)),"margen_minimo_px":min(margins),"ancho":sheet.width,"alto":sheet.height}


def render_effect(name: str, frame: int) -> Image.Image:
    t=frame/63
    im=Image.new("RGBA",(CELL,CELL))
    d=ImageDraw.Draw(im,"RGBA")
    if name=="herradura_proyectil":
        # Giro de hierro: la herradura mantiene el centro; el motor mueve el proyectil.
        layer=Image.new("RGBA",(72,72));ld=ImageDraw.Draw(layer,"RGBA")
        horseshoe(ld,36,34,20,(210,189,123,255))
        ld.arc((14,12,58,56),15,165,fill=(250,232,171,200),width=2)
        layer=layer.rotate(360*t,resample=Image.Resampling.BICUBIC,expand=False)
        im.alpha_composite(layer,(92,92))
        d.line((61,128+round(2*math.sin(12*math.pi*t)),86,128),fill=(238,220,170,round(70+40*math.sin(math.pi*t)**2)),width=3)
    elif name=="botella_vuelo":
        layer=Image.new("RGBA",(70,70));ld=ImageDraw.Draw(layer,"RGBA")
        ld.rounded_rectangle((27,18,44,53),radius=4,fill=(92,154,142,170),outline=(217,233,211,230),width=3)
        ld.rectangle((31,10,39,19),fill=(74,103,77,220),outline=(206,218,185,220),width=2)
        ld.rectangle((31,7,39,12),fill=(157,106,61,255))
        layer=layer.rotate(440*t,resample=Image.Resampling.BICUBIC,expand=False)
        im.alpha_composite(layer,(93,93))
        d.line((68,130,91,126),fill=(185,215,199,90),width=2)
    elif name=="botella_rotura":
        if t<.18:
            d.rounded_rectangle((119,108,137,153),radius=4,fill=(89,151,137,170),outline=(219,232,203,240),width=3)
        else:
            spread=10+66*smooth((t-.18)/.80)
            fade=max(.25,1-.70*(t-.18)/.82)
            for k in range(9):
                a=2*math.pi*k/9+.2*frame
                x=round(128+math.cos(a)*spread);y=round(130+math.sin(a)*spread*.65)
                tri=[(x,y),(x+round(5*math.cos(a+.9)),y+round(8*math.sin(a+.9))),
                     (x+round(8*math.cos(a-.8)),y+round(7*math.sin(a-.8)))]
                d.polygon(tri,fill=(126,191,177,round(225*fade)),outline=(230,244,222,round(190*fade)))
    elif name=="perdigones":
        for k in range(7):
            a=(k-3)*.20
            x=round(120+22*math.sin(2*math.pi*t+k*.8))
            y=round(128+53*math.sin(a)+4*math.cos(4*math.pi*t+k))
            r=3+(k%2)
            d.ellipse((x-r,y-r,x+r,y+r),fill=(223,207,156,255))
            d.line((x-18,y+1,x-7,y),fill=(237,219,173,140),width=2)
    elif name=="polvo_embestida":
        for k in range(5):
            phase=(t+k*.17)%1
            x=round(90+50*phase+15*math.sin(2*math.pi*(t+k*.2)))
            y=round(144-30*phase+k*5)
            rad=round(8+15*phase)
            alpha=round(115*(1-phase)+25)
            d.ellipse((x-rad,y-rad,x+rad,y+rad),fill=(176,158,131,alpha))
    return im


def main() -> None:
    manifest={"version":1,"distribucion":"8x8, 64 cuadros cronológicos, fila por fila",
              "celda_px":CELL,"fps_sugeridos":40,"orientacion":"derecha; reflejar la celda individual para izquierda",
              "ancla_pie_celda_px":[128,235],"nota":"No reflejar toda la hoja. Los fotogramas intermedios se construyen de poses fuente con movimiento continuo; no son 64 dibujos a mano independientes.",
              "personajes":{},"efectos":{}}
    for actor,actions in ACTORS.items():
        manifest["personajes"][actor]={}
        for action in actions:
            poses=source_poses(actor,action)
            frames=[render_actor(actor,action,i,poses) for i in range(FRAMES)]
            path=BASE/actor/(action+"_8x8_64.png")
            stats=save_sheet(frames,path)
            events={"fotograma_proyectil":37} if action in ("lanzar_herradura","lanzar_botella","apuntar_disparar","disparar_escopeta") else {}
            if action=="recargar":events={"fotograma_listo":55}
            if action=="caida_final":events={"fotograma_tendido":48,"mantener_ultimo":True}
            if action=="entregar_llaves":events={"fotograma_entrega":50}
            manifest["personajes"][actor][action]={"archivo":str(path.relative_to(ROOT)),"bucle":action in ("caminar","caminar_n3","caminar_armado","perseguir","volar","celebrar","sigilo","alerta"),"eventos":events,**stats}
            print(actor,action,stats["cuadros_distintos"],"únicos",stats["margen_minimo_px"],"margen")
    for effect in EFFECTS:
        frames=[render_effect(effect,i) for i in range(FRAMES)]
        path=BASE/"efectos"/(effect+"_8x8_64.png")
        stats=save_sheet(frames,path)
        manifest["efectos"][effect]={"archivo":str(path.relative_to(ROOT)),"bucle":effect in ("herradura_proyectil","botella_vuelo","perdigones","polvo_embestida"),"render_px":48 if effect!="perdigones" else 28,**stats}
        print("EFECTO",effect,stats["cuadros_distintos"],"únicos",stats["margen_minimo_px"],"margen")
    (BASE/"MANIFIESTO_ACCIONES_64.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n")


if __name__=="__main__":main()
