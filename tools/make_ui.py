# Makes the on-screen images: view buttons, "Press E" prompts, captions and the crosshair.
# Usage: python make_ui.py <output folder>
# To change a prompt or caption, edit the TEXT table below and run this again.
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

out = sys.argv[1]
FONT = "C:/Windows/Fonts/bahnschrift.ttf"
ITALIC = "C:/Windows/Fonts/segoeuii.ttf"

#  key        prompt (what E does)        caption (shown while the camera looks at it)
TEXT = {
    "ac":      ("Check the AC",            "Dexter's trophy box: one blood slide per... hobby."),
    "walkman": ("Press play",              "Dexter's relaxing playlist. Very relaxing. Totally normal."),
    "shisha":  ("Light the shisha",        "Even serial killers need a break."),
    "tul8te":  ("Play Tul8te",             "Private concert. Tul8te has been waiting all night."),
    "lamp":    ("Switch on the lamps",     "Lights on. Time to get to work."),
    "katanas": ("Take a katana",           "Deadpool left these. Maximum effort."),
    "syringe": ("Pick up the syringe",     "M99. Tonight's special."),
    "bag":     ("Check the bag",           "...Is that bag moving?"),
}

def font(path, size):
    return ImageFont.truetype(path, size)

def rounded_panel(width, height, alpha=170, border=(255, 255, 255, 60)):
    img = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([1, 1, width - 2, height - 2], radius=height // 4,
                        fill=(12, 12, 14, alpha), outline=border, width=2)
    return img, d

# --- view buttons: 384 x 64, key number in a red box + label
for name, number, label in (("top", "1", "TOP"), ("front", "2", "FRONT"),
                            ("side", "3", "SIDE"), ("perspective", "4", "PERSPECTIVE")):
    img, d = rounded_panel(384, 64)
    d.rounded_rectangle([12, 12, 52, 52], radius=6, fill=(170, 20, 20, 255))
    d.text((32, 32), number, font=font(FONT, 28), fill="white", anchor="mm")
    d.text((218, 32), label, font=font(FONT, 28), fill=(235, 235, 235), anchor="mm")
    img.save(f"{out}/button_{name}.png")

# --- prompts: 720 x 80, a key cap "E" + what it does
for key, (prompt, caption) in TEXT.items():
    img, d = rounded_panel(720, 80)
    d.rounded_rectangle([18, 14, 70, 66], radius=8, fill=(240, 240, 240, 255))
    d.text((44, 40), "E", font=font(FONT, 34), fill=(20, 20, 20), anchor="mm")
    d.text((395, 40), prompt, font=font(FONT, 34), fill="white", anchor="mm")
    img.save(f"{out}/prompt_{key}.png")

    # --- captions: 1200 x 80, white italic text with a soft dark shadow, no panel
    img = Image.new("RGBA", (1200, 80), (0, 0, 0, 0))
    shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).text((600, 42), caption, font=font(ITALIC, 36), fill=(0, 0, 0, 230), anchor="mm")
    img = Image.alpha_composite(img, shadow.filter(ImageFilter.GaussianBlur(3)))
    ImageDraw.Draw(img).text((600, 40), caption, font=font(ITALIC, 36), fill=(245, 240, 230), anchor="mm")
    img.save(f"{out}/caption_{key}.png")

# --- crosshair: small soft dot, 32 x 32
img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.ellipse([10, 10, 22, 22], fill=(0, 0, 0, 120))
d.ellipse([12, 12, 20, 20], fill=(255, 255, 255, 220))
img.save(f"{out}/crosshair.png")
print("ui saved")
