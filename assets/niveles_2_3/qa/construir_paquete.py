"""Prepara sprites/props y valida rutas de los mapas de niveles 2 y 3."""
from __future__ import annotations

import json
import math
from collections import deque
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT.parents[2] / "_ARCHIVO_NO_RUNTIME" / "fuentes_acciones_niveles_2_3"
W, H = 2172, 720


def rect(name, x, y, w, h, kind="solid"):
    return dict(nombre=name, x=x, y=y, w=w, h=h, tipo=kind)


MAPS = {
    "n2_camino_alba": {
        "walkable_foot_bounds": [50, 454, 2120, 655], "spawn": [175, 545], "goal": [2010, 540],
        "obstacles": [rect("carro_grano", 765, 465, 210, 105), rect("sacos", 1090, 465, 125, 75),
                      rect("rocas_bajas", 1335, 603, 210, 56)],
        "triggers": [rect("huellas_carro", 535, 495, 115, 95, "investigar"), rect("sacos_robados", 1110, 510, 105, 68, "rescate"), rect("puerta_cabana", 1910, 478, 220, 130, "salida")],
    },
    "n2_cabana_piso1": {
        "walkable_foot_bounds": [95, 475, 2080, 673], "spawn": [165, 600], "goal": [2010, 585],
        "obstacles": [rect("mesa", 320, 475, 310, 95), rect("cajas", 1310, 470, 225, 86),
                      rect("barril", 1700, 476, 75, 82)],
        "triggers": [rect("almacen_comida", 1150, 495, 115, 105, "liberar"), rect("escalera", 1870, 485, 230, 150, "salida")],
    },
    "n2_cabana_piso2": {
        "walkable_foot_bounds": [65, 402, 2100, 591], "spawn": [210, 535], "goal": [1835, 520],
        "obstacles": [rect("aparador", 340, 405, 190, 89), rect("mesa_jones", 1510, 407, 170, 82)],
        "triggers": [rect("jones", 1740, 435, 240, 145, "jefe"), rect("escalera_bajada", 65, 445, 180, 140, "retorno")],
    },
    "n2_granja_animal": {
        "walkable_foot_bounds": [90, 460, 2110, 660], "spawn": [340, 550], "goal": [1870, 540],
        "obstacles": [rect("heno_izquierdo", 0, 490, 210, 100), rect("heno_derecho", 1990, 480, 182, 120)],
        "triggers": [rect("muro_mandamientos", 1030, 460, 550, 175, "lectura")],
    },
    "n3_pueblo_exilio": {
        "walkable_foot_bounds": [65, 446, 2100, 664], "spawn": [170, 550], "goal": [1980, 540],
        "obstacles": [rect("fuente", 990, 435, 220, 80), rect("piedras", 1430, 605, 160, 55)],
        "triggers": [rect("rastros_perros", 420, 472, 160, 110, "historia"), rect("salida_pueblo", 1900, 460, 210, 140, "salida")],
    },
    "n3_perimetro_sigilo": {
        "walkable_foot_bounds": [70, 440, 2100, 667], "spawn": [165, 565], "goal": [1990, 565],
        "obstacles": [rect("pacas_izq", 355, 465, 178, 103), rect("carro", 775, 460, 237, 95),
                      rect("barriles", 1110, 468, 128, 85), rect("seto", 1340, 460, 232, 95),
                      rect("pacas_der", 1730, 462, 150, 98)],
        "triggers": [rect("puerta_granero", 1940, 460, 175, 155, "salida")],
    },
    "n3_arena_final": {
        "walkable_foot_bounds": [65, 415, 2100, 670], "spawn": [225, 560], "goal": [1720, 545],
        "obstacles": [rect("carreta_izq", 85, 435, 220, 84), rect("caja_izq", 490, 450, 150, 75),
                      rect("pacas_der", 1840, 425, 245, 92)],
        "triggers": [rect("entrada_napoleon", 1530, 450, 300, 190, "jefe"), rect("herradura_boxer", 1060, 520, 100, 100, "legado")],
    },
}


def make_props():
    src = Image.open(ROOT / "props/fuentes/props_atlas_original.png").convert("RGBA")
    names = ["carro_grano", "cajas_madera", "paca_heno", "barril", "bebedero", "escalera"]
    for i, name in enumerate(names):
        x, y = (i % 3) * 512, (i // 3) * 512
        tile = src.crop((x, y, x + 512, y + 512))
        a = tile.getchannel("A")
        a = a.point(lambda v: 0 if v < 35 else v)
        tile.putalpha(a)
        box = a.getbbox()
        if not box:
            raise ValueError("Prop vacío: " + name)
        tile.crop(box).save(ROOT / "props" / (name + ".png"), optimize=True)


def make_dog():
    src = Image.open(ROOT / "sprites/fuentes/perro_atlas_original.png").convert("RGBA")
    out = Image.new("RGBA", (2048, 2048))
    meta = []
    for row in range(8):
        for col in range(8):
            # El original generado tiene solapamiento vertical en las filas 1 y 3.
            # Reutilizar las ocho poses completas con offset de ciclo evita piernas cortadas.
            source_row = 0 if row == 1 else 2 if row == 3 else row
            source_col = (col + 4) % 8 if row in (1, 3) else col
            # Las celdas exteriores de los perfiles vienen cortadas.
            if row >= 4 and source_col == 0: source_col = 1
            if row >= 4 and source_col == 7: source_col = 6
            l = round(source_col * src.width / 8)
            r = round((source_col + 1) * src.width / 8)
            t = round(source_row * src.height / 8)
            b = round((source_row + 1) * src.height / 8)
            if source_row == 2: b += 24  # pezuñas traseras al siguiente segmento
            tile = src.crop((l, t, r, b))
            pix = tile.load()
            tw, th = tile.size
            # Extraer solo el mayor componente oscuro: elimina los restos de
            # perros de filas vecinas y los píxeles blancos del fondo.
            eligible = bytearray(tw * th)
            for yy in range(th):
                for xx in range(tw):
                    rr,gg,bb,_ = pix[xx,yy]
                    if min(rr,gg,bb) < 224: eligible[yy*tw+xx] = 1
            seen = bytearray(tw*th)
            largest=[]
            for seed in range(tw*th):
                if not eligible[seed] or seen[seed]: continue
                seen[seed]=1; q=deque([seed]); group=[]
                while q:
                    k=q.popleft(); group.append(k);xx=k%tw;yy=k//tw
                    for nx,ny in ((xx-1,yy),(xx+1,yy),(xx,yy-1),(xx,yy+1)):
                        nk=ny*tw+nx
                        if 0<=nx<tw and 0<=ny<th and eligible[nk] and not seen[nk]:seen[nk]=1;q.append(nk)
                if len(group)>len(largest):largest=group
            alpha = Image.new("L", (tw, th), 0)
            ap=alpha.load()
            for k in largest: ap[k%tw,k//tw]=255
            tile.putalpha(alpha)
            bbox = alpha.getbbox()
            if not bbox: raise ValueError(f"Perro frame vacío {row},{col}")
            tile = tile.crop(bbox)
            scale = min(204 / tile.width, 205 / tile.height)
            tile = tile.resize((round(tile.width*scale), round(tile.height*scale)), Image.Resampling.LANCZOS)
            ox = col*256+(256-tile.width)//2
            oy = row*256+230-tile.height
            out.alpha_composite(tile, (ox,oy))
            meta.append({"fila":row,"columna":col,"fuente_fila":source_row,"fuente_columna":source_col,"bbox_destino":[ox,oy,tile.width,tile.height]})
    out.save(ROOT / "sprites/perro_guardian_adulto_8x8.png", optimize=True)
    (ROOT / "sprites/perro_guardian_adulto_8x8.json").write_text(json.dumps({"columnas":8,"filas":8,"celda":[256,256],"frames":meta,"nota":"64 celdas, 4 direcciones x 16; columnas extremas laterales corregidas."},ensure_ascii=False,indent=2))


def validate_and_write_maps():
    font = ImageFont.load_default()
    for name, spec in MAPS.items():
        bounds = spec["walkable_foot_bounds"]
        solids = spec["obstacles"]
        for o in solids:
            assert o["w"]>0 and o["h"]>0 and 0<=o["x"]<W and 0<=o["y"]<H
        # Pie del actor de 28 x 18: inflar obstáculos para probar una ruta real.
        step=12
        def free(cell):
            x,y=cell[0]*step,cell[1]*step
            if not(bounds[0]+14<=x<=bounds[2]-14 and bounds[1]+9<=y<=bounds[3]-9):return False
            return not any(o["x"]-14<=x<=o["x"]+o["w"]+14 and o["y"]-9<=y<=o["y"]+o["h"]+9 for o in solids)
        start=tuple(round(v/step) for v in spec["spawn"])
        goal=tuple(round(v/step) for v in spec["goal"])
        queue=deque([start]); prev={start:None}
        while queue:
            p=queue.popleft()
            if abs(p[0]-goal[0])<=2 and abs(p[1]-goal[1])<=2: break
            for n in ((p[0]-1,p[1]),(p[0]+1,p[1]),(p[0],p[1]-1),(p[0],p[1]+1)):
                if n not in prev and free(n): prev[n]=p;queue.append(n)
        else: raise ValueError("Sin ruta libre: "+name)
        path=[]
        while p is not None: path.append((p[0]*step,p[1]*step)); p=prev[p]
        path.reverse()
        img=Image.open(ROOT/"mapas"/(name+".png")).convert("RGBA")
        overlay=Image.new("RGBA",img.size); d=ImageDraw.Draw(overlay)
        d.rectangle(bounds,outline=(25,220,105,180),width=4)
        for o in solids:
            b=[o["x"],o["y"],o["x"]+o["w"],o["y"]+o["h"]]
            d.rectangle(b,fill=(220,30,50,95),outline=(255,40,40,240),width=3)
            d.text((b[0],max(0,b[1]-14)),o["nombre"],font=font,fill=(255,255,255,255))
        for tr in spec["triggers"]:
            b=[tr["x"],tr["y"],tr["x"]+tr["w"],tr["y"]+tr["h"]]
            d.rectangle(b,outline=(70,180,255,220),width=3)
        if len(path)>1:d.line(path,fill=(250,230,45,240),width=4)
        for pt,c in [(spec["spawn"],(30,255,60,255)),(spec["goal"],(255,35,250,255))]:
            x,y=pt;d.ellipse((x-11,y-11,x+11,y+11),fill=c)
        Image.alpha_composite(img,overlay).convert("RGB").save(ROOT/"qa"/(name+"_colisiones.jpg"),quality=84)
        spec["ruta_validada_pasos"] = len(path)
    (ROOT/"mapas/colisiones_y_eventos.json").write_text(json.dumps({"version":1,"coordenadas":"mundo 2172x720; pie del actor","tamano_mundo":[W,H],"escenas":MAPS},ensure_ascii=False,indent=2))


def make_action_sheets():
    dst=ROOT/"sprites/acciones";dst.mkdir(exist_ok=True)
    sources=[("boxer_caida_4x4_16","boxer_8x8.png","caida"),
             ("bola_de_nieve_embestida_4x4_16","bola_de_nieve_8x8.png","embestida"),
             ("napoleon_embestida_4x4_16","napoleon_8x8.png","embestida")]
    anim=ROOT.parent/"animaciones"
    for name,file,action in sources:
        src=Image.open(anim/file).convert("RGBA"); cell=src.width//8
        sheet=Image.new("RGBA",(1280,1280))
        if action=="caida":
            kneel=Image.open(ARCHIVE/"boxer_de_rodillas.png").convert("RGBA")
            rest=Image.open(ARCHIVE/"boxer_reposo_final.png").convert("RGBA")
        for i in range(16):
            row=6+(i//8);col=i%8
            actor=src.crop((col*cell,row*cell,(col+1)*cell,(row+1)*cell))
            bbox=actor.getchannel("A").getbbox()
            if not bbox:raise ValueError(name+": frame vacío")
            actor=actor.crop(bbox)
            h=178 if action=="caida" else 144
            actor=actor.resize((round(actor.width*h/actor.height),h),Image.Resampling.LANCZOS)
            if action=="caida":
                frame=Image.new("RGBA",(320,320))
                if i<=5:pose=actor
                elif i<=10:
                    kh=143-round((i-6)*4)
                    pose=kneel.resize((252,kh),Image.Resampling.LANCZOS)
                else:
                    rh=102-round((i-11)*3)
                    pose=rest.resize((270,rh),Image.Resampling.LANCZOS)
                frame.alpha_composite(pose,(160-pose.width//2,275-pose.height))
                sheet.alpha_composite(frame,((i%4)*320,(i//4)*320))
            else:
                push=round(18*math.sin(math.pi*i/15))
                x=160-actor.width//2+push; y=270-actor.height+round(7*math.sin(math.pi*i/3))
                sheet.alpha_composite(actor,(i%4*320+x,i//4*320+y))
        sheet.save(dst/(name+".png"),optimize=True)
    (dst/"layout.json").write_text(json.dumps({"columnas":4,"filas":4,"celda":[320,320],"duracion_sugerida_por_frame_ms":75,"nota":"Acciones complementarias; la locomoción principal usa atlas 8x8 de 64 frames."},ensure_ascii=False,indent=2))


if __name__ == "__main__":
    make_props();make_dog();make_action_sheets();validate_and_write_maps()
    print("7 mapas con ruta validada, 6 props, perro 64 frames y acciones 16 frames preparados")
