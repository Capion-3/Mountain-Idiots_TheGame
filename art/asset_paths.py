"""Where each drawing lives in assets/ (one folder per topic). Shared by the art scripts."""
CHARACTERS = ["rudy", "bo", "bjorn", "zippy", "ace", "grumbo"]
TILES = {"rock", "rock_left", "rock_right", "rock_stone", "rock_crack", "snow_top", "snow_corner_left",
         "snow_corner_right", "ice", "ice_top", "crumble_1", "crumble_2", "crumble_3", "spikes", "icicles", "plank"}
ITEMS = {"cabbage", "gem", "pad_pixel", "flag_off", "flag_on", "summit_flag"}
DECOR = {"pine", "bush", "boulder", "sign", "snowman", "goat", "cloud", "bird_a", "bird_b"}
EFFECTS = {"fart_small", "fart_medium", "fart_large"}
UI = {"btn_wood", "btn_wood_hi", "panel_paper", "star_on", "star_off", "coin", "cabin"}


def asset_path(name):
    """'rudy_step_a' -> 'characters/rudy/step_a', 'rock' -> 'tiles/rock', ..."""
    for c in CHARACTERS:
        if name.startswith(c + "_"):
            return "characters/%s/%s" % (c, name[len(c) + 1:])
    if name.startswith("kaboomer_"):
        return "enemies/kaboomer/" + name[len("kaboomer_"):]
    if name.startswith("icon_"):
        return "ui/icons/" + name[len("icon_"):]
    for folder, names in (("tiles", TILES), ("items", ITEMS), ("decor", DECOR), ("effects", EFFECTS), ("ui", UI)):
        if name in names:
            return folder + "/" + name
    raise KeyError("no folder for asset '%s' - add it to art/asset_paths.py" % name)
