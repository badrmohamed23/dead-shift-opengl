# Removes the red studio background from the Tul8te photo so the
# cardboard cutout in the game is shaped like him (transparent around him).
# Usage: python make_cutout.py input.png output.png
import sys
from collections import deque
from PIL import Image, ImageFilter

source = Image.open(sys.argv[1]).convert("RGB")
width, height = source.size
pixels = source.load()

def looks_like_background(x, y):
    r, g, b = pixels[x, y]
    return r > 25 and r > 3.0 * g and r > 2.5 * b

# Flood fill from every border pixel, but only through background-coloured
# pixels, so red details inside his outfit are kept.
background = [[False] * height for _ in range(width)]
queue = deque()
for x in range(width):
    queue.append((x, 0)); queue.append((x, height - 1))
for y in range(height):
    queue.append((0, y)); queue.append((width - 1, y))
while queue:
    x, y = queue.popleft()
    if x < 0 or y < 0 or x >= width or y >= height or background[x][y]:
        continue
    if not looks_like_background(x, y):
        continue
    background[x][y] = True
    queue.extend([(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)])

# Keep only the biggest connected piece (him) and drop small leftover specks.
label = [[-1] * height for _ in range(width)]
sizes = []
for sx in range(width):
    for sy in range(height):
        if background[sx][sy] or label[sx][sy] >= 0:
            continue
        piece = len(sizes)
        count = 0
        queue = deque([(sx, sy)])
        while queue:
            x, y = queue.popleft()
            if x < 0 or y < 0 or x >= width or y >= height:
                continue
            if background[x][y] or label[x][y] >= 0:
                continue
            label[x][y] = piece
            count += 1
            queue.extend([(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)])
        sizes.append(count)
biggest = sizes.index(max(sizes))

alpha = Image.new("L", (width, height), 0)
alpha_pixels = alpha.load()
for x in range(width):
    for y in range(height):
        if label[x][y] == biggest:
            alpha_pixels[x, y] = 255
# Shrink the outline by one pixel and soften it so no red fringe remains.
alpha = alpha.filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(0.7))

result = source.convert("RGBA")
result.putalpha(alpha)
result = result.crop(alpha.getbbox())
result.save(sys.argv[2])
print("saved", sys.argv[2], result.size)
