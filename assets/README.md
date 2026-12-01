# WARVA visual assets

`title/start_screen_loop.mp4`: original animated Start scene supplied by the project owner. `title/start_screen_loop.gif` is its 640×360, 12 fps runtime conversion. CMake embeds the GIF in the executable, and the renderer loops its frames beneath the live menu controls. The MP4 remains the editable source; the earlier generated cloud and traffic sprites are no longer rendered.

`title/java-afternoon.png`, `title/cloud.png`, `title/motorcycle.png`, and `title/car.png` are earlier visual studies. The current Start page does not load them.

`fonts/PixelifySans-Regular.ttf` is embedded for the in-game interface. Copyright the Pixelify Sans Project Authors under the SIL Open Font License in `fonts/LICENSE-PixelifySans.txt`. Atkinson Hyperlegible, Gohu 14, and DejaVu Sans are retained as earlier typography studies.

## Dialogue portraits

`characters/portraits/bapak-emak-dialogue.png` was generated with the built-in ImageGen tool, using the original WARVA character designs as the basis for both portraits.

```text
Create one transparent side-by-side sprite atlas for the original indie game WARVA, 2D pixel art visual novel dialogue portraits of Bapak in the LEFT half and Emak in the RIGHT half. Both waist-up, facing slightly toward the center, looking at the viewer with warmly expressive eyes and a natural welcoming smile. Bapak: jolly middle-aged Javanese warung owner, black peci, dark bushy mustache, muted olive green t-shirt, brown geometric batik sarong glimpsed at waist, one open welcoming hand. Emak: friendly middle-aged Javanese warung owner, terracotta hijab, dark teal green flower-print daster, cream apron, folded hands. Hand-drawn flat 2D RPG pixel art with intentional clusters, dark warm contours, rich warm late-afternoon highlights, retro 32-bit adventure quality. Both complete silhouettes end at the waist and have equal visual scale. Keep the two characters completely separate with a wide transparent gutter at the image midpoint and safe margins. Isolated transparent background, no props, no text, no watermark, no border, no decorative shapes. Landscape atlas.
```

All binary assets are embedded by `cmake/EmbedAssets.cmake`; the executable does not load them from disk at runtime. No runtime network connection is used.

## Animated sprite prompts

- Motorcycle: recreate the parked Indonesian step-through motorcycle from the title illustration as a standalone transparent game sprite, preserving its pixel style, palette, proportions, and side view.
- Car: draw a small Indonesian family hatchback in the same 16-bit pixel style and foreground perspective as the parked motorcycle, on a transparent canvas.
- Cloud: isolate a compact elongated cumulus cloud with the background's white, pale cyan, mint, and lavender pixel clusters, on a transparent canvas.

## Final illustration prompt

Create a NEW 16:9 game title BACKGROUND, using the supplied image as the strict visual STYLE reference. Match its genuinely low-resolution 16-bit Japanese adventure-game pixel art: flat clustered pixels, precisely stepped organic cloud silhouettes, cyan/turquoise banded sky, cream highlights, mint green and muted lavender cloud shadows, teal atmospheric distant town, green foliage, sharp sparse details. Render as if authored on a 640x360 pixel canvas then nearest-neighbor enlarged. NO painterly brushwork, NO 3D rendering, NO gradients, NO smooth realistic lighting, NO noisy micro-detail. Scene is an original peaceful street in Java Indonesia: vast dramatic summer cumulus clouds across upper two-thirds, distant green hills and town, power poles with hanging cables at left, mint-green masonry fence beside a narrow canal, tiled pedestrian pavement across bottom. At the RIGHT side stands a small authentic Javanese roadside warung with terracotta tiled pitched roof, weathered teak serving window, kettle and glass jars, green apron staff partly visible. Small empty cream signboard over window (NO text). One parked motorcycle. Warung occupies rightmost 35 percent, sky and canal left half remain open and quiet for separate UI overlays. Side-on scenic view, horizon at 60 percent height, NOT isometric floating board. Cozy ordinary Indonesian everyday life, restrained hand-authored pixel shapes exactly in the graphical language of the reference. No UI, no writing, no watermark. Output one finished scene.

## Playable 3D characters (Bapak / Emak)

- `characters/models/bapak.glb` and `characters/models/emak.glb`: original Y-up 3D meshes, +Z facing forward. Pixel clothing patterns combine surface cells with an embedded UV texture atlas, sampled with nearest filtering.
- `characters/concepts/bapak-emak-v1.png`: visual concept only, not a runtime sprite.
- Rebuild meshes and the matching embedded `src/CharacterModels.h` with `python3 tools/build_characters.py` (Python with Pillow).
- The same mesh geometry is rendered in character selection and gameplay, using orthographic projection and a depth-tested 128×192 pixel render with nearest filtering. The world itself remains the existing isometric scene.
- GLBs are static meshes, without skeletons or animation clips. Runtime arm/foot movement is procedural; production skeletal rigging and authored walk cycles remain future work.
- Choose with A/D, arrow keys, or click a card. Enter or **Mulai Main** starts with the selected character; Esc returns to the title from selection.

The editable pixel atlas is `characters/textures/character-pixel-atlas.png`. It is generated with the meshes and embedded in both GLBs and the runtime header. Painted folds use a small discrete palette, with no interpolation or mipmaps.
