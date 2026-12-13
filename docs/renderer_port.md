# Renderer

Izanagi replaces the PS2 sky2 device and pipeline seams with a native renderer.
The game and RenderWare still own scene traversal, materials and draw ordering;
port code translates their requests into graphics operations. The implementation
is in `src/render/`, with RenderWare-facing overrides in `src/platform/` and
`overrides/`.

## RenderWare and GS behavior

The device supplies RenderWare's system requests, render-state operations and
standard functions. Pipeline nodes handle the platform-specific work that would
otherwise produce PS2 DMA, GIF and VIF packets. Port changes should preserve the
game's guest data layouts and the ordering of its draws, not translate hardware
packets instruction by instruction.

Materials animate through RpMatFX: the game's UV animation interpolators rewrite a
material's UV transform matrix every frame (eye and mouth sheets, scrolling TV and
portal surfaces, battle arena backdrops). The atomic and world-sector draws read
that matrix from the material's matfx record and apply it to the vertex UVs before
sampling, as the GS pipeline did. `render_smoke` checks the frame sequences of a
stepped (blink) and a scrolling (portal, arena) transform on both draw paths.

The dual-texture effect of RpMatFX (effect kinds 4 and 6) draws a material's triangles a second time with another texture over the first, with the
material's own RwBlendFunction pair, no alpha test and no depth write. The second pass reads the geometry's (or world sector's) second UV set
(`texCoords[1]`); the atomic vertex carries both sets. The Dojima living room's walls use it for the shared 128x128 wall-shadow texture: without
the pass every wall is a few levels too bright, and drawing it with the first UV set instead of the second over-darkens them.

Effects that rewrite a geometry's vertices every frame (RpGeometryLock, new vertices, RpGeometryUnlock: the strike's star and rays, 62 atomics) are drawn from the atomic cache, whose key includes the geometry's `lockedSinceLastInst` word. RenderWare clears that word when it instances a geometry; the port's cache entry is the instance, so the word is cleared when the entry takes the vertices and the next lock changes the key. Left set, the first frame's vertices were drawn for ever and the star was never seen. `render_smoke` locks, moves and relocks a geometry and checks the pixels and the cleared word.

The environment-map effect (kind 2) draws the triangles a second time with the environment texture looked up by the camera-space normal, added to the frame
(ALPHA 0x68, FIX 0x80), tinted by the effect's coefficient, fogged to black, with no alpha test and the game's depth write. Its colour is faint (the umbrellas'
coefficient is 0.1); what matters is the depth: a material whose first pass fails its alpha test under AFAIL FB_ONLY or RGB_ONLY writes no depth there, and the
environment pass, which has no alpha test, writes it over every pixel of the triangles. The vinyl umbrella canopies of the rainy mornings (alpha 0x39 under GEQUAL 0x5f,
RGB_ONLY) are drawn that way, and without the pass the walls drawn after them painted over the canopies. `render_smoke` draws such an atomic and a farther quad after it.

GS behavior that matters to output includes alpha and destination-alpha tests,
colour and depth write masks, blending, indexed texture and palette handling,
and the pixel-centre convention. Texture sampling and raster coverage must remain
consistent when rendering at enhanced resolution. See
[video and presentation](platform/video_presentation.md) for the player-facing
resolution, aspect and presentation settings.

Cameras have a projection type. Most are perspective; the field's shadow camera is parallel (`RwCameraSetProjectionType(camera, 2)`):
its x and y are camera-space coordinates over the view window with no divide by depth, and depth is linear between its near and far planes.
`p4gl_camera_object_matrix` builds the matrix for both, so a draw into the 128x128 shadow texture stays the size the game placed it.
A perspective matrix there shrinks the player to one texel and the ground shadow disappears.

## 10. OpenGL ES 3.0 path (one renderer source for Windows, Linux, macOS, Android and iOS)

The default renderer uses the OpenGL ES 3.0 subset. Set `P4PC_GL_API=gl` to
request desktop OpenGL 3.3 core where available; `P4PC_GL_API=gles` selects the
ES path. macOS uses ANGLE for its ES path, with desktop OpenGL as a fallback
when an ES display is unavailable. See [macOS](platform/macos.md) for package
and platform limitations.

## Resolution and widescreen

The game's main virtual coordinates remain 640×448. Resolution controls change
physical render-target size, not guest coordinates. Widescreen changes the
camera's horizontal view while retaining the interface layout; presentation
then fits the render target to the drawable. Native-size captures compare
directly, and scaled captures require an appropriate reduction before comparing
against a native-size reference. See [video and presentation](platform/video_presentation.md).

## Testing and diagnostics

The renderer smoke tests exercise real renderer paths and require a graphics
context. Tests that load game files require a disc image and executable supplied
by the user; image-comparison tests also need their reference captures. Those
files and resulting captures do not belong in the repository. See
[testing](platform/testing.md) and [BUILDING.md](../BUILDING.md) for the public
build and test workflow. A successful build or synthetic fixture alone does not
establish visual or gameplay equivalence on every GPU.
