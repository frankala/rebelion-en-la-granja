"""Renderiza siete GIF narrativos, vistas MP4 con voz y un manifiesto de sincronía."""
from __future__ import annotations

import json
import math
import subprocess
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from mutagen.mp3 import MP3
import imageio_ffmpeg

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT.parent
ARCHIVE = ROOT.parents[2] / "_ARCHIVO_NO_RUNTIME" / "fuentes_acciones_niveles_2_3"
OUT = ROOT / "cinematicas"
VOZ = ROOT / "audio/voces_elevenlabs"
EDGE_ARCHIVE = ROOT / "audio/obsoletos_edge/voces_neurales"
OUT.mkdir(exist_ok=True, parents=True)
VOZ.mkdir(exist_ok=True, parents=True)
FPS = 20
SIZE = (800, 450)
FONT_PATH = "/System/Library/Fonts/Supplemental/Arial.ttf"
FONT = ImageFont.truetype(FONT_PATH, 26)
SMALL = ImageFont.truetype(FONT_PATH, 17)

ACTORS = {
    "boxer": (ASSETS / "animaciones/boxer_8x8.png", 8, 138),
    "snowball": (ASSETS / "animaciones/bola_de_nieve_8x8.png", 8, 108),
    "napoleon": (ASSETS / "animaciones/napoleon_8x8.png", 8, 112),
    "jones": (ROOT / "sprites/acciones_64/jones/caminar_8x8_64.png", 8, 139),
    "dog": (ROOT / "sprites/perro_guardian_adulto_8x8.png", 8, 86),
    "puppy": (ROOT / "sprites/perro_guardian_adulto_8x8.png", 8, 50),
    "rat": (ASSETS / "animaciones/rata_dorada_8x8.png", 8, 43),
    "mayor": (ASSETS / "animaciones/viejo_mayor_8x8.png", 8, 105),
    "cow": (ASSETS / "animaciones/vaca_8x8.png", 8, 105),
    "hen": (ASSETS / "animaciones/gallina_8x8.png", 8, 62),
}
SHEETS = {k: Image.open(v[0]).convert("RGBA") for k, v in ACTORS.items()}
MAPS = {p.stem: Image.open(p).convert("RGB") for p in (ROOT / "mapas").glob("*.png")}
SIGN = Image.open(ROOT/"props/rotulo_granja_animal.png").convert("RGBA")
MAPS["n2_granja_animal"] = Image.alpha_composite(MAPS["n2_granja_animal"].convert("RGBA"),SIGN).convert("RGB")
DEATH = {"kneel":Image.open(ARCHIVE/"boxer_de_rodillas.png").convert("RGBA"),
         "rest":Image.open(ARCHIVE/"boxer_reposo_final.png").convert("RGBA")}
FLYING_RAVEN = [Image.open(ARCHIVE/"cuervo_vuelo_arriba.png").convert("RGBA"),
                Image.open(ARCHIVE/"cuervo_vuelo_abajo.png").convert("RGBA")]
BOXER_STILLS = [Image.open(ROOT/"cinematicas/fuentes_rehechas"/f"boxer_0{i}_{suffix}.png").convert("RGB")
                for i,suffix in [(1,"defiende"),(2,"ultimatum"),(3,"de_rodillas"),(4,"despedida")]]
DUEL_STILLS = [Image.open(ROOT/"cinematicas/fuentes_rehechas"/name).convert("RGB") for name in
               ("duelo_01_desafio.png", "duelo_02_choque.png", "duelo_03_despues.png")]
JONES_STILL = Image.open(ROOT/"cinematicas/fuentes_rehechas/jones_03_ropero.png").convert("RGB")
MILL_STILLS = [Image.open(ROOT/"cinematicas/fuentes_rehechas"/name).convert("RGB") for name in
               ("molino_01_snowball.png", "molino_02_napoleon.png")]

SCENES = [
 {"id":"n2_01_rastro_y_plan", "shots":[
  {"bg":"n2_camino_alba","camera":480,"speaker":"boxer","text":"Jones se llevó el grano y marcó animales para venderlos.","actors":[["boxer",700,570,920,570,"right"],["snowball",290,570,510,570,"right"]]},
  {"bg":"n2_camino_alba","camera":1110,"speaker":"snowball","text":"Las aves distraerán. Las ratas abrirán el costado.","actors":[["snowball",1310,555,1510,555,"right"],["boxer",900,565,1080,565,"right"],["flying_raven",1000,280,1260,260,"right"],["rat",1590,560,1770,560,"right"]]},
  {"bg":"n2_camino_alba","camera":1720,"speaker":"boxer","text":"Yo sacaré el grano. Nadie se quedará atrás.","actors":[["boxer",1620,555,1850,555,"right"],["snowball",1250,555,1490,555,"right"]]}]},
 {"id":"n2_02_entrada_y_jones", "shots":[
  {"bg":"n2_cabana_piso1","camera":620,"speaker":"jones","text":"¡Fuera de mi casa! Ese grano es mío.","actors":[["jones",720,590,770,590,"left"],["boxer",200,595,420,595,"right"]]},
  {"bg":"n2_cabana_piso1","camera":1490,"speaker":"snowball","text":"Los nuestros están encerrados. Ábranles la puerta.","actors":[["snowball",1340,595,1560,595,"right"],["boxer",900,595,1110,595,"right"],["rat",1740,604,1840,604,"right"]]},
  {"bg":"n2_cabana_piso2","camera":1540,"speaker":"boxer","text":"Lleven las llaves. Yo detendré a Jones.","actors":[["boxer",1200,535,1630,535,"right"],["jones",1880,535,1740,535,"left"]]}]},
 {"id":"n2_03_granja_animal", "shots":[
  {"bg":"n2_granja_animal","camera":610,"speaker":"snowball","text":"Esta granja ya no pertenece a un hombre.","actors":[["snowball",650,565,790,565,"right"],["boxer",280,565,420,565,"right"]]},
  {"bg":"n2_granja_animal","camera":1260,"speaker":"napoleon","text":"Necesitaremos orden. Yo cuidaré a los cachorros.","actors":[["napoleon",1120,550,1170,550,"front"],["puppy",1400,565,1350,565,"left"]]},
  {"bg":"n2_granja_animal","camera":1530,"speaker":"boxer","text":"Que ninguna cría vuelva a temer al hambre.","actors":[["boxer",1320,565,1470,565,"right"],["snowball",1840,565,1820,565,"left"]]}]},
 {"id":"n3_00_molino_y_trampa", "shots":[
  {"bg":"n2_cabana_piso2","camera":0,"speaker":"snowball","text":"Trabajamos hasta caer. Este molino podría aliviar a todos.","actors":[]},
  {"bg":"n2_cabana_piso2","camera":0,"speaker":"napoleon","text":"Entraste en la cabaña prohibida. Las reglas también valen para ti.","actors":[]}]},
 {"id":"n3_01_acusacion_y_exilio", "shots":[
  {"bg":"n2_granja_animal","camera":1350,"speaker":"napoleon","text":"Bola de Nieve robó los planos. Perros, síganlo.","actors":[["napoleon",1320,555,1250,555,"left"],["dog",1690,570,1470,570,"left"]]},
  {"bg":"n2_granja_animal","camera":740,"speaker":"snowball","text":"Ese molino alimentaría a todos. Los planos son míos.","actors":[["snowball",940,555,660,555,"left"],["dog",1200,555,1050,555,"left"]]},
  {"bg":"n3_pueblo_exilio","camera":810,"speaker":"boxer","text":"No vi ningún robo. Pero ya van tras él.","actors":[["boxer",750,565,870,565,"right"],["snowball",1180,560,930,560,"left"]]}]},
 {"id":"n3_02_prueba_y_regreso", "shots":[
  {"bg":"n3_pueblo_exilio","camera":490,"speaker":"mayor","text":"Ningún animal debe mandar como mandaban los hombres.","actors":[["snowball",700,560,760,560,"front"],["mayor",400,470,440,470,"front"]]},
  {"bg":"n3_pueblo_exilio","camera":1360,"speaker":"snowball","text":"Si vuelvo sin pruebas, traeré otra pelea.","actors":[["snowball",1150,565,1400,565,"right"]]},
  {"bg":"n3_perimetro_sigilo","camera":1190,"speaker":"boxer","text":"Reconozco su letra. El molino era para todos.","actors":[["boxer",1000,570,1260,570,"right"],["snowball",1350,570,1480,570,"right"],["dog",1800,555,1750,555,"left"]]}]},
 {"id":"n3_03_boxer_se_interpone", "shots":[
  {"bg":"n3_arena_final","camera":700,"speaker":"boxer","text":"Abrí la puerta para salvarnos, no para encerrarnos.","actors":[["boxer",650,570,900,570,"right"],["snowball",340,570,520,570,"right"]]},
  {"bg":"n3_arena_final","camera":1280,"speaker":"napoleon","text":"Aparta, Boxer. Esta granja necesita obediencia.","actors":[["napoleon",1450,565,1390,565,"left"],["boxer",920,570,1210,570,"right"],["dog",1650,560,1510,560,"left"]]},
  {"bg":"n3_arena_final","camera":1620,"speaker":"boxer","text":"No la mía. Cuida de ellos, Bola de Nieve.","actors":[["boxer",1340,570,1590,578,"right"],["snowball",1100,570,1260,570,"right"],["napoleon",1830,565,1800,565,"left"]]}]},
 {"id":"n3_04_duelo_y_voto", "shots":[
  {"bg":"n3_arena_final","camera":1040,"speaker":"snowball","text":"No ganaré esta pelea para ocupar su lugar.","actors":[["snowball",700,560,1110,560,"right"],["napoleon",1400,560,1270,560,"left"]]},
  {"bg":"n3_arena_final","camera":1400,"speaker":"napoleon","text":"Sin un jefe, todo lo que hicimos se perderá.","actors":[["snowball",1160,560,1400,560,"right"],["napoleon",1620,560,1480,590,"left"]]},
  {"bg":"n2_granja_animal","camera":1080,"speaker":"snowball","text":"Boxer murió por una granja libre. Que decidan todos.","actors":[["snowball",1050,560,1160,560,"front"],["cow",1490,565,1450,565,"left"],["hen",1690,565,1600,565,"left"]]}]},
]

def duration(path):
    return MP3(str(path)).info.length


def actor_image(name, direction, frame, height):
    sheet=SHEETS[name]
    n=ACTORS[name][1]
    cell=sheet.width//n
    if name == "jones":
        # Sus acciones son 64 cuadros cronológicos, no filas direccionales.
        index=(frame*4)%64
        row=index//8
        col=index%8
    else:
        base={"front":0,"back":2,"left":4,"right":6}[direction]
        row=base+((frame//8)%2)
        col=frame%8
    im=sheet.crop((col*cell,row*cell,(col+1)*cell,(row+1)*cell))
    if name == "jones" and direction == "left":
        im=im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    box=im.getchannel("A").getbbox()
    if not box:return Image.new("RGBA",(1,1))
    im=im.crop(box)
    w=max(1,round(height*im.width/im.height))
    return im.resize((w,height),Image.Resampling.LANCZOS)


def render_boxer_still(shot, local_frame, shot_frames):
    """Cuatro planos ilustrados: nadie atraviesa a otro ni cambia de escala."""
    frac=local_frame/max(1,shot_frames-1)
    time_s=local_frame/FPS
    if shot["speaker"]=="boxer" and shot["camera"]==700: index=0
    elif shot["speaker"]=="napoleon": index=1
    else: index=2 if time_s < shot.get("_voice_len",4.5)-0.15 else 3
    src=BOXER_STILLS[index]
    # Movimiento de cámara menor de 2%; los personajes dentro del cuadro no se deslizan.
    sw,sh=src.size
    crop_w, crop_h=round(sw*0.97),round(sh*0.97)
    dx=round((sw-crop_w)*(0.3+0.4*frac))
    dy=round((sh-crop_h)*0.5)
    canvas=src.crop((dx,dy,dx+crop_w,dy+crop_h)).resize(SIZE,Image.Resampling.LANCZOS).convert("RGBA")
    d=ImageDraw.Draw(canvas,"RGBA")
    d.rounded_rectangle((15,15,122,45),radius=9,fill=(13,19,31,175))
    d.text((26,20),"NIVEL 3",font=SMALL,fill=(255,245,213,255))
    if 0.2 <= time_s <= shot.get("_voice_len",4.5)+0.2:
        d.rectangle((0,350,800,450),fill=(9,12,21,218))
        d.rectangle((0,350,800,353),fill=(212,175,95,255))
        who="NAPOLEÓN" if shot["speaker"]=="napoleon" else "BOXER"
        d.text((28,361),who,font=SMALL,fill=(255,205,116,255))
        words=shot["text"].split(); lines=[""]
        for word in words:
            candidate=(lines[-1]+" "+word).strip()
            if d.textbbox((0,0),candidate,font=FONT)[2]>744 and lines[-1]:lines.append(word)
            else:lines[-1]=candidate
        for i,line in enumerate(lines[:2]):
            d.text((28,383+i*28),line,font=FONT,fill=(247,244,236,255))
    if index==1 and frac>0.88:
        impact=max(0,1-abs(frac-0.92)*35)
        if impact:
            cx,cy=507,243
            rr=round(6+14*impact)
            d.ellipse((cx-rr,cy-rr,cx+rr,cy+rr),fill=(255,231,156,round(240*impact)))
            for vx,vy in [(-35,-18),(-42,4),(-26,25),(8,-36),(30,-20)]:
                d.line((cx,cy,cx+vx,cy+vy),fill=(255,248,211,round(200*impact)),width=2)
    fade=min(1,local_frame/7,(shot_frames-1-local_frame)/7)
    if fade<1:canvas=Image.alpha_composite(canvas,Image.new("RGBA",SIZE,(0,0,0,round(230*(1-fade)))))
    if index==3 and time_s>shot.get("_voice_len",4.5)+1.0:
        dark=round(150*min(1,(time_s-shot["_voice_len"]-1.0)/2.2))
        canvas=Image.alpha_composite(canvas,Image.new("RGBA",SIZE,(0,0,0,dark)))
    return canvas.convert("RGB")


def render_story_still(src, shot, local_frame, shot_frames, scene_id):
    """Plano fijo con movimiento de cámara sutil; la acción está en la ilustración."""
    frac=local_frame/max(1,shot_frames-1)
    time_s=local_frame/FPS
    sw,sh=src.size
    crop_w,crop_h=round(sw*0.97),round(sh*0.97)
    dx=round((sw-crop_w)*(0.15+0.7*frac))
    dy=round((sh-crop_h)*0.5)
    canvas=src.crop((dx,dy,dx+crop_w,dy+crop_h)).resize(SIZE,Image.Resampling.LANCZOS).convert("RGBA")
    d=ImageDraw.Draw(canvas,"RGBA")
    d.rounded_rectangle((15,15,122,45),radius=9,fill=(13,19,31,175))
    d.text((26,20),"NIVEL 2" if scene_id.startswith("n2") else "NIVEL 3",font=SMALL,fill=(255,245,213,255))
    if scene_id=="n3_00_molino_y_trampa":
        d.rounded_rectangle((603,15,784,46),radius=8,fill=(13,19,31,185))
        d.text((616,21),"MESES DESPUÉS",font=SMALL,fill=(255,232,178,255))
    if 0.2 <= time_s <= shot.get("_voice_len",4.5)+0.2:
        d.rectangle((0,350,800,450),fill=(9,12,21,218))
        d.rectangle((0,350,800,353),fill=(212,175,95,255))
        who={"boxer":"BOXER","snowball":"BOLA DE NIEVE","napoleon":"NAPOLEÓN"}[shot["speaker"]]
        d.text((28,361),who,font=SMALL,fill=(255,205,116,255))
        words=shot["text"].split(); lines=[""]
        for word in words:
            candidate=(lines[-1]+" "+word).strip()
            if d.textbbox((0,0),candidate,font=FONT)[2]>744 and lines[-1]:lines.append(word)
            else:lines[-1]=candidate
        for i,line in enumerate(lines[:2]):
            d.text((28,383+i*28),line,font=FONT,fill=(247,244,236,255))
    fade=min(1,local_frame/6,(shot_frames-1-local_frame)/6)
    if fade<1:
        canvas=Image.alpha_composite(canvas,Image.new("RGBA",SIZE,(0,0,0,round(220*(1-fade)))))
    return canvas.convert("RGB")


def render_frame(shot, local_frame, shot_frames, scene_id):
    if scene_id=="n3_03_boxer_se_interpone":
        return render_boxer_still(shot,local_frame,shot_frames)
    if scene_id=="n3_00_molino_y_trampa":
        return render_story_still(MILL_STILLS[0 if shot["speaker"]=="snowball" else 1],shot,local_frame,shot_frames,scene_id)
    if scene_id=="n3_04_duelo_y_voto":
        return render_story_still(DUEL_STILLS[SCENES[-1]["shots"].index(shot)],shot,local_frame,shot_frames,scene_id)
    if scene_id=="n2_02_entrada_y_jones" and shot["speaker"]=="boxer":
        return render_story_still(JONES_STILL,shot,local_frame,shot_frames,scene_id)
    frac=local_frame/max(1,shot_frames-1)
    bg=MAPS[shot["bg"]]
    # 1280 píxeles de mundo visibles: cada plano usa posición de cámara propia.
    camera=shot["camera"]+45*math.sin(math.pi*frac)
    left=max(0,min(bg.width-1280,round(camera-640)))
    canvas=bg.crop((left,0,left+1280,720)).resize(SIZE,Image.Resampling.LANCZOS).convert("RGBA")
    d=ImageDraw.Draw(canvas,"RGBA")
    label="NIVEL 2" if scene_id.startswith("n2") else "NIVEL 3"
    d.rounded_rectangle((15,15,122,45),radius=9,fill=(13,19,31,175))
    d.text((26,20),label,font=SMALL,fill=(255,245,213,255))
    if scene_id=="n3_01_acusacion_y_exilio" and shot["speaker"]=="napoleon":
        d.rounded_rectangle((603,15,784,46),radius=8,fill=(13,19,31,185))
        d.text((616,21),"MESES DESPUÉS",font=SMALL,fill=(255,232,178,255))
    actors=[]
    for name,x1,y1,x2,y2,direction in shot["actors"]:
        x=x1+(x2-x1)*frac
        y=y1+(y2-y1)*frac
        actors.append((y,name,x,direction))
    for y,name,x,direction in sorted(actors):
        if name=="flying_raven":
            bird=FLYING_RAVEN[(local_frame//5)%2]
            bw=94
            bird=bird.resize((bw,round(bw*bird.height/bird.width)),Image.Resampling.LANCZOS)
            sx=round((x-left)*SIZE[0]/1280-bw/2)
            sy=round(y*SIZE[1]/720-bird.height/2)
            canvas.alpha_composite(bird,(sx,sy))
            continue
        h=ACTORS[name][2]
        frame=(local_frame//2)%16
        sprite=actor_image(name,direction,frame,h)
        if scene_id=="n3_03_boxer_se_interpone" and shot["speaker"]=="boxer" and shot["camera"]==1620 and name=="boxer":
            if frac>=0.70:
                base=DEATH["rest"]; sprite=base.resize((247,82),Image.Resampling.LANCZOS)
            elif frac>=0.50:
                base=DEATH["kneel"]; sprite=base.resize((218,110),Image.Resampling.LANCZOS)
            else:
                # El caballo camina cada vez más lento antes de arrodillarse.
                sprite=actor_image(name,direction,min(15,round(frac*12)),h)
        if scene_id=="n3_02_prueba_y_regreso" and shot["speaker"]=="mayor" and name=="mayor":
            alpha=sprite.getchannel("A").point(lambda v:round(v*0.46))
            sprite.putalpha(alpha)
        sx=round((x-left)*SIZE[0]/1280-sprite.width/2)
        sy=round(y*SIZE[1]/720-sprite.height)
        shx=sx+sprite.width//2
        if not (scene_id=="n3_02_prueba_y_regreso" and name=="mayor"):
            d.ellipse((shx-28,round(y*SIZE[1]/720)-4,shx+28,round(y*SIZE[1]/720)+6),fill=(0,0,0,80))
        canvas.alpha_composite(sprite,(sx,sy))
    if scene_id=="n3_04_duelo_y_voto" and shot["speaker"]=="napoleon":
        flash=max(0,1-abs(frac-0.78)*6)
        if flash:
            d=ImageDraw.Draw(canvas,"RGBA")
            cx=round((1430-left)*SIZE[0]/1280);cy=round(493*SIZE[1]/720)
            for radius in (9,16,24):d.ellipse((cx-radius,cy-radius,cx+radius,cy+radius),outline=(255,216,129,round(220*flash)),width=3)
    if scene_id=="n3_03_boxer_se_interpone" and shot["camera"]==1620:
        shotflash=max(0,1-abs(frac-0.49)*25)
        if shotflash:
            d=ImageDraw.Draw(canvas,"RGBA")
            fx=round((1742-left)*SIZE[0]/1280);fy=round(520*SIZE[1]/720)
            rr=round(10+20*shotflash)
            d.ellipse((fx-rr,fy-rr,fx+rr,fy+rr),fill=(255,230,146,round(200*shotflash)))
            d.line((fx-8,fy,fx-116,fy-25),fill=(255,238,185,round(145*shotflash)),width=3)
    if scene_id=="n3_04_duelo_y_voto" and shot["speaker"]=="snowball" and shot["bg"]=="n2_granja_animal":
        d=ImageDraw.Draw(canvas,"RGBA")
        hx=round((1330-left)*SIZE[0]/1280);hy=round(575*SIZE[1]/720)
        d.arc((hx-23,hy-23,hx+23,hy+23),14,166,fill=(210,177,100,255),width=7)
        d.ellipse((hx-20,hy+4,hx-14,hy+10),fill=(210,177,100,255))
    d=ImageDraw.Draw(canvas,"RGBA")
    if 0.2 <= local_frame/FPS <= shot.get("_voice_len",4.5)+0.2:
        d.rectangle((0,350,800,450),fill=(9,12,21,218))
        d.rectangle((0,350,800,353),fill=(212,175,95,255))
        who={"boxer":"BOXER","snowball":"BOLA DE NIEVE","napoleon":"NAPOLEÓN","jones":"JONES","mayor":"RECUERDO DEL VIEJO MAYOR"}[shot["speaker"]]
        d.text((28,361),who,font=SMALL,fill=(255,205,116,255))
        # Ajuste simple a dos líneas sin cortar palabras.
        words=shot["text"].split(); lines=[""]
        for word in words:
            test=(lines[-1]+" "+word).strip()
            if d.textbbox((0,0),test,font=FONT)[2]>744 and lines[-1]:lines.append(word)
            else:lines[-1]=test
        for i,line in enumerate(lines[:2]):d.text((28,383+i*28),line,font=FONT,fill=(247,244,236,255))
    # Corte de plano con fundido breve. La imagen siempre tiene movimiento real.
    fade=min(1,local_frame/5,(shot_frames-1-local_frame)/5)
    if fade<1:
        black=Image.new("RGBA",SIZE,(0,0,0,round(230*(1-fade))))
        canvas=Image.alpha_composite(canvas,black)
    if scene_id=="n3_03_boxer_se_interpone" and shot["camera"]==1620 and frac>0.78:
        darkness=round(140*(frac-0.78)/0.22)
        canvas=Image.alpha_composite(canvas,Image.new("RGBA",SIZE,(0,0,0,darkness)))
    return canvas.convert("RGB")


def make_preview(scene, timings, gif):
    mp4=OUT/(scene["id"]+"_con_voz.mp4")
    inputs=[str(VOZ/f"{scene['id']}_{i+1:02d}_{sh['speaker']}.mp3") for i,sh in enumerate(scene["shots"])]
    cmd=[imageio_ffmpeg.get_ffmpeg_exe(),"-y","-loglevel","error","-i",str(gif)]
    for p in inputs:cmd += ["-i",p]
    shot_fx=scene["id"]=="n3_03_boxer_se_interpone"
    if shot_fx:cmd += ["-i",str(ASSETS/"audio/fx_disparo.wav")]
    filters=[]
    for i,t in enumerate(timings,1):
        delay=round((t["inicio_voz_s"])*1000)
        filters.append(f"[{i}:a]adelay={delay}|{delay},volume=1[a{i}]")
    if shot_fx:
        delay=round((timings[2]["inicio_plano_s"]-0.4)*1000)
        filters.append(f"[{len(inputs)+1}:a]adelay={delay}|{delay},volume=0.35[afx]")
    total=timings[-1]["fin_plano_s"]
    mixed="".join(f"[a{i}]" for i in range(1,len(inputs)+1))+("[afx]" if shot_fx else "")
    filters.append(mixed+f"amix=inputs={len(inputs)+(1 if shot_fx else 0)}:duration=longest:dropout_transition=0,aresample=async=1,apad=whole_dur={total}[aout]")
    cmd += ["-filter_complex",";".join(filters),"-map","0:v","-map","[aout]","-c:v","libx264","-pix_fmt","yuv420p","-vf",f"fps={FPS}","-c:a","aac","-b:a","160k","-shortest",str(mp4)]
    subprocess.run(cmd,check=True)


def render():
    manifest={"fps":FPS,"tamano":list(SIZE),"nota":"Las vistas MP4 contienen solo voces ElevenLabs; los GIF no contienen audio. Los clips Edge están archivados y no son activos.","cinematicas":[]}
    for scene in SCENES:
        frames=[]; timings=[];now=0;all_voiced=True
        for i,shot in enumerate(scene["shots"]):
            voice_file=VOZ/f"{scene['id']}_{i+1:02d}_{shot['speaker']}.mp3"
            ready=voice_file.exists()
            all_voiced &= ready
            timing_file=voice_file if ready else EDGE_ARCHIVE/voice_file.name
            voice_len=duration(timing_file)
            shot["_voice_len"]=voice_len
            shot_len=max(3.25,voice_len+(3.5 if scene["id"]=="n3_03_boxer_se_interpone" and i==2 else 0.55))
            count=math.ceil(shot_len*FPS)
            timings.append({"plano":i+1,"inicio_plano_s":round(now,3),"inicio_voz_s":round(now+0.2,3) if ready else None,"duracion_voz_s":round(voice_len,3) if ready else None,"fin_plano_s":round(now+count/FPS,3),"personaje":shot["speaker"],"texto":shot["text"],"archivo_voz":str(voice_file.relative_to(ROOT)) if ready else None,"estado_voz":"elevenlabs" if ready else "pendiente_por_cupo","mapa":shot["bg"]})
            for f in range(count):frames.append(render_frame(shot,f,count,scene["id"]))
            now+=count/FPS
        gif=OUT/(scene["id"]+".gif")
        pal=[f.quantize(colors=96,method=Image.Quantize.FASTOCTREE) for f in frames]
        pal[0].save(gif,save_all=True,append_images=pal[1:],duration=round(1000/FPS),loop=0,optimize=True,disposal=2)
        if all_voiced:make_preview(scene,timings,gif)
        manifest["cinematicas"].append({"id":scene["id"],"gif":str(gif.relative_to(ROOT)),"preview_mp4":str((OUT/(scene["id"]+"_con_voz.mp4")).relative_to(ROOT)) if all_voiced else None,"duracion_s":round(now,3),"frames_renderizados":len(frames),"frames_gif":Image.open(gif).n_frames,"voces_completas":all_voiced,"evento_fx":{"archivo":"../audio/fx_disparo.wav","segundo":round(timings[2]["inicio_plano_s"]-0.4,3),"volumen":0.35} if scene["id"]=="n3_03_boxer_se_interpone" else None,"planos":timings})
        print(scene["id"],len(frames),"frames",round(now,2),"s")
    (ROOT/"SINCRONIA_CINEMATICAS.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2))


if __name__=="__main__":
    render()
