"""Build 0.99B button art into the two-frame OZT sheets used by MuMain.

The classic button icons are 24x24 OZJ images. MuMain's button widget keeps
36x29 hitboxes and reads normal/pressed frames from a 36x58 OZT sheet. Center
the old icon in each frame; this preserves the existing layout and click area.

    python tools/ui099b/convert_buttons.py --previsualizar out/buttons.png
    python tools/ui099b/convert_buttons.py --instalar
"""

import argparse
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageDraw

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO))
from tools.ui099b.convert_slots import load_ozt, load_ozj, save_ozt  # noqa: E402

ORIGEN = REPO.parent / "MuClient" / "Data" / "Interface"
DESTINO = REPO / "src" / "bin" / "Data" / "Interface"
FRAME = (36, 29)

# (normal icon, pressed icon, MuMain's two-frame texture)
BUTTONS = [
    ("exit_01.OZJ", "exit_02.OZJ", "newui_exit_00.OZT"),
    ("repair_01.OZJ", "repair_02.OZJ", "newui_repair_00.OZT"),
    ("btn_pshop.OZJ", "btn_pshop.OZJ", "newui_Bt_openshop.OZT"),
    ("btn_pshop2.OZJ", "btn_pshop2.OZJ", "newui_Bt_closeshop.OZT"),
]


def make_sheet(normal_path: Path, pressed_path: Path) -> Image.Image:
    sheet = Image.new("RGBA", (FRAME[0], FRAME[1] * 2), (0, 0, 0, 0))
    for state, path in enumerate((normal_path, pressed_path)):
        icon = load_ozj(path).convert("RGBA")
        if icon.size != (24, 24):
            raise ValueError(f"Unexpected classic button size {icon.size}: {path.name}")
        x = (FRAME[0] - icon.width) // 2
        y = state * FRAME[1] + (FRAME[1] - icon.height) // 2
        sheet.alpha_composite(icon, (x, y))
    return sheet


def render_preview(sheets: list[tuple[str, Image.Image]], path: Path) -> None:
    scale = 2
    row_height = 142
    preview = Image.new("RGBA", (500, row_height * len(sheets)), (30, 30, 30, 255))
    draw = ImageDraw.Draw(preview)
    for row, (name, classic) in enumerate(sheets):
        y = row * row_height
        current_path = DESTINO / name
        draw.text((12, y + 8), f"0.99B -> {name}", fill=(240, 240, 240, 255))
        current = load_ozt(current_path) if current_path.is_file() else Image.new("RGBA", classic.size)
        preview.alpha_composite(classic.resize((classic.width * scale, classic.height * scale)), (12, y + 32))
        preview.alpha_composite(current.resize((current.width * scale, current.height * scale)), (240, y + 32))
        draw.text((12, y + 118), "classic", fill=(180, 180, 180, 255))
        draw.text((240, y + 118), "current", fill=(180, 180, 180, 255))
    path.parent.mkdir(parents=True, exist_ok=True)
    preview.convert("RGB").save(path)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--previsualizar", metavar="PNG")
    parser.add_argument("--instalar", action="store_true")
    args = parser.parse_args()

    if not args.previsualizar and not args.instalar:
        parser.error("Use --previsualizar ou --instalar.")
    if not ORIGEN.is_dir() or not DESTINO.is_dir():
        raise FileNotFoundError("Install the compatible Data package and original 0.99B client first.")

    sheets = []
    for normal, pressed, target in BUTTONS:
        normal_path, pressed_path = ORIGEN / normal, ORIGEN / pressed
        if not normal_path.is_file() or not pressed_path.is_file():
            raise FileNotFoundError(f"Missing classic button asset: {normal} / {pressed}")
        sheets.append((target, make_sheet(normal_path, pressed_path)))

    if args.previsualizar:
        render_preview(sheets, Path(args.previsualizar))
        print(f"Preview saved to {args.previsualizar}")
    if args.instalar:
        backup = DESTINO.parent / "Interface.s6"
        if not backup.exists():
            shutil.copytree(DESTINO, backup)
            print(f"Backup saved to {backup}")
        for name, image in sheets:
            save_ozt(image, DESTINO / name)
        print(f"Installed {len(sheets)} classic button textures.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
