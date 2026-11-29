"""Verifica atlas entregados y produce vistas animadas para revisión visual."""
from __future__ import annotations

import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "sprites/acciones_64"
MANIFEST = BASE / "MANIFIESTO_ACCIONES_64.json"
QA = ROOT / "qa"
CELL = 256
PREVIEWS = [
    ("boxer", "lanzar_herradura"), ("boxer", "caida_final"),
    ("bola_de_nieve", "carga_herradura"), ("napoleon", "tomar_escopeta"),
    ("napoleon", "disparar_escopeta"), ("napoleon", "derrota"),
    ("napoleon", "caminar_n3"), ("napoleon", "caminar_armado"),
    ("jones", "tomar_escopeta"), ("jones", "apuntar_disparar"),
    ("humano_botella", "lanzar_botella"), ("humano_horca", "estocada"),
    ("humano_llaves", "proteger_llaves"),
    ("humano_llaves", "entregar_llaves"),
    ("perro_guardian", "embestida"), ("cuervo", "volar"),
    ("escolta_rojo", "caer"),
]


def frames_from_atlas(atlas: Image.Image) -> list[Image.Image]:
    return [atlas.crop(((i % 8) * CELL, (i // 8) * CELL,
                        (i % 8 + 1) * CELL, (i // 8 + 1) * CELL)) for i in range(64)]


def preview(actor: str, action: str, frames: list[Image.Image]) -> None:
    # Un GIF de QA reduce tamaño, pero lee los 64 cuadros originales en orden.
    output = QA / "reels_acciones_64"
    output.mkdir(exist_ok=True)
    bg_frames = []
    for idx, frame in enumerate(frames):
        backdrop = Image.new("RGBA", (256, 256), (37, 46, 50, 255))
        draw = ImageDraw.Draw(backdrop)
        draw.line((20, 235, 236, 235), fill=(134, 149, 135), width=2)
        backdrop.alpha_composite(frame)
        draw.text((8, 7), f"{actor} / {action}", fill=(245, 238, 220))
        draw.text((8, 226), f"{idx + 1:02d}/64", fill=(245, 238, 220))
        bg_frames.append(backdrop.convert("P", palette=Image.Palette.ADAPTIVE, colors=128))
    path = output / f"{actor}_{action}.gif"
    bg_frames[0].save(path, save_all=True, append_images=bg_frames[1:],
                      duration=[20 if i % 2 == 0 else 30 for i in range(64)],
                      loop=0, disposal=2, optimize=False)


def main() -> None:
    data = json.loads(MANIFEST.read_text())
    entries = [(actor, action, info) for actor, actions in data["personajes"].items()
               for action, info in actions.items()]
    entries += [("efectos", action, info) for action, info in data["efectos"].items()]
    errors = []
    for actor, action, info in entries:
        path = ROOT / info["archivo"]
        if not path.exists():
            errors.append(f"FALTA {path}")
            continue
        with Image.open(path) as atlas:
            if atlas.size != (2048, 2048) or atlas.mode != "RGBA":
                errors.append(f"FORMATO {actor}/{action}: {atlas.size}, {atlas.mode}")
            frames = frames_from_atlas(atlas)
            if any(not frame.getchannel("A").getbbox() for frame in frames):
                errors.append(f"VACÍO {actor}/{action}")
            # Las derrotas mantienen el cuerpo tendido; fragmentos de botella se apagan.
            minimum = 15 if action in ("derrota", "caer") else 50 if action == "botella_rotura" else 55
            if info["cuadros_distintos"] < minimum:
                errors.append(f"POCA VARIACIÓN {actor}/{action}: {info['cuadros_distintos']} (<{minimum})")
            if info["margen_minimo_px"] < 4:
                errors.append(f"RECORTE POSIBLE {actor}/{action}: margen {info['margen_minimo_px']}")
            if (actor, action) in PREVIEWS:
                preview(actor, action, frames)

    report = [
        "QA DE SPRITES DE NIVELES 2 Y 3 · 64 CUADROS POR ACCIÓN",
        f"Personajes: {len(data['personajes'])}",
        f"Acciones de personajes: {sum(len(v) for v in data['personajes'].values())}",
        f"Efectos/proyectiles: {len(data['efectos'])}",
        f"Cuadros totales: {64 * len(entries)}",
        "Formato esperado: atlas PNG RGBA 2048x2048, 8 columnas x 8 filas, celda 256x256.",
        f"Mínimo de cuadros distintos: {min(i['cuadros_distintos'] for _, _, i in entries)}",
        "Las derrotas sostienen la pose final; ese sostén es deliberado y no un cuadro vacío.",
        f"Margen alfa mínimo: {min(i['margen_minimo_px'] for _, _, i in entries)} px",
        f"Errores: {len(errors)}",
        *errors,
        "",
        "Vistas animadas: qa/reels_acciones_64/ (17 muestras, 64 cuadros cada una).",
        "Este QA comprueba archivos. La integración y pruebas jugables en Windows siguen pendientes.",
    ]
    (QA / "QA_SPRITES_64.txt").write_text("\n".join(report) + "\n")
    print("\n".join(report))
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
