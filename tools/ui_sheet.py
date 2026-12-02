"""Turn ui-shots PPM captures into PNGs and one labelled contact sheet per board."""
import pathlib
import sys

from PIL import Image, ImageDraw


def sheet(folder: pathlib.Path) -> None:
    shots = sorted(folder.glob("*.ppm"))
    if not shots:
        return
    images = []
    for path in shots:
        image = Image.open(path).convert("RGB")
        image.save(path.with_suffix(".png"))
        images.append((path.stem, image))
    width, height = images[0][1].size
    columns = 6
    rows = (len(images) + columns - 1) // columns
    label = 16
    out = Image.new("RGB", (columns * (width + 8), rows * (height + label + 8)), (40, 40, 40))
    draw = ImageDraw.Draw(out)
    for index, (name, image) in enumerate(images):
        x = (index % columns) * (width + 8) + 4
        y = (index // columns) * (height + label + 8) + 4
        draw.text((x, y), name, fill=(230, 230, 230))
        out.paste(image, (x, y + label))
    out.save(folder.parent / f"sheet-{folder.name}.png")


if __name__ == "__main__":
    root = pathlib.Path(sys.argv[1])
    for board in ("LCD_169", "AMOLED_18"):
        sheet(root / board)
