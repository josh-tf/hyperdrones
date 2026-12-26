# Models and icons

The port and drone are the game's own models. Our lights and engines sit on top, built by `scripts/make-models.py`. The parts, light textures, icons and `bounds.json` are in `assets/`, so a build needs nothing else.

To rebuild them (Blender 4.3, headless) you need two things that are not in this repo: the parts kit in `../tools/blender-parts`, and the game's files in `vanilla/`.

```bash
blender -b --factory-startup --python scripts/make-models.py
```

- **Port:** one mesh a tier, in its Blueprint.
- **Drone:** one mesh for each bone it moves with (`wing_l`, `wing_r`, and `drone` from Mk.4). Each client attaches them (`AddParts`).

The build menu icons are the game's pictures with a tier badge. The mod's own icon is drawn from `assets/icon128.svg`:

```bash
magick -background none -density 384 assets/icon128.svg -resize 128x128 PNG32:Hyperdrones/Resources/Icon128.png
```

## Pictures

`docs/media/render-*.png` are trimmed renders of every tier on a clear background:

```bash
blender -b --factory-startup --python scripts/render-looks.py -- <out dir> <drone|port> <tier> [size] clear
```

`node scripts/make-banner.mjs` makes them into the banner, logo and line-ups, and draws the route window. That one is a drawing: change it when `HyperdronesWidget.cpp` changes.
