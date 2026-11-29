"""Separa clips que el juego debe reproducir a ambos lados de una fase jugable."""
from __future__ import annotations

import json
import subprocess
from pathlib import Path

import imageio_ffmpeg
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "cinematicas"
SRC = json.loads((ROOT / "SINCRONIA_CINEMATICAS.json").read_text())
SEGMENTS = {
    "n2_02_entrada_y_jones": [
        ("n2_02_piso1", 0, 2, "entrada_cabana_antes_combate"),
        ("n2_02_jones_piso2", 2, 3, "llegada_piso2_antes_jefe"),
    ],
    "n3_02_prueba_y_regreso": [
        ("n3_02_recuerdo", 0, 2, "tras_reunir_pruebas_antes_sigilo"),
        ("n3_02_reencuentro", 2, 3, "contactar_boxer_despues_sigilo"),
    ],
    "n3_04_duelo_y_voto": [
        ("n3_04_duelo", 0, 2, "antes_fase_final_jugable"),
        ("n3_04_voto", 2, 3, "despues_derrotar_napoleon"),
    ],
}


def cut_gif(source: Path, target: Path, start_s: float, end_s: float) -> int:
    src = Image.open(source)
    elapsed = 0.0
    frames = []
    delays = []
    for index in range(src.n_frames):
        src.seek(index)
        delay = src.info.get("duration", 50)
        midpoint = elapsed + delay / 2000
        if start_s <= midpoint < end_s:
            frames.append(src.convert("RGB").quantize(colors=96, method=Image.Quantize.FASTOCTREE))
            delays.append(delay)
        elapsed += delay / 1000
    if not frames:
        raise RuntimeError(f"Corte vacío: {target.name}")
    frames[0].save(target, save_all=True, append_images=frames[1:],
                   duration=delays, loop=0, optimize=True, disposal=2)
    return len(frames)


def main() -> None:
    result = {"nota": "Usar los cortes para la progresión; los siete GIF largos quedan como vista completa.", "cortes": []}
    for scene in SRC["cinematicas"]:
        for name, first, last, trigger in SEGMENTS.get(scene["id"], []):
            plans = scene["planos"][first:last]
            start = plans[0]["inicio_plano_s"]
            end = plans[-1]["fin_plano_s"]
            gif = OUT / f"{name}.gif"
            mp4 = OUT / f"{name}_con_voz.mp4"
            cut_gif(ROOT / scene["gif"], gif, start, end)
            count = Image.open(gif).n_frames
            subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), "-y", "-loglevel", "error",
                            "-ss", str(start), "-i", str(ROOT / scene["preview_mp4"]),
                            "-t", str(round(end - start, 3)), "-c:v", "libx264",
                            "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "160k", str(mp4)], check=True)
            result["cortes"].append({
                "id": name, "origen": scene["id"], "activar_en": trigger,
                "gif": str(gif.relative_to(ROOT)), "preview_mp4": str(mp4.relative_to(ROOT)),
                "duracion_s": round(end - start, 3), "frames_gif": count,
                "planos": [{**p, "inicio_plano_s": round(p["inicio_plano_s"] - start, 3),
                            "inicio_voz_s": round(p["inicio_voz_s"] - start, 3),
                            "fin_plano_s": round(p["fin_plano_s"] - start, 3)} for p in plans],
            })
            print(name, count, "frames", round(end - start, 2), "s")
    (ROOT / "CORTES_PARA_CODIGO.json").write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n")


if __name__ == "__main__":
    main()
