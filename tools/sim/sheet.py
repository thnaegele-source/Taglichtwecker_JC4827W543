"""Kontaktbogen aller Vorschaubilder: sheet.py ziel.png bild1.png ..."""
import sys
from PIL import Image
names = sys.argv[2:]
cols = 2
sheet = Image.new("RGB", (cols * 490 + 10, (len(names) + 1) // cols * 282 + 10), "white")
for i, n in enumerate(names):
    sheet.paste(Image.open(n), (10 + i % cols * 490, 10 + i // cols * 282))
sheet.save(sys.argv[1])
