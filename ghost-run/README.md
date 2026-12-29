# Ghost Run

Draw a circuit and race your best lap. The yellow car is yours. The cyan car replays the earlier run at its original pace. The included challenge starts at **16.858 seconds**.

## Drive

Open `run.cmd` after building. Hold the left mouse button and guide the pointer along the road about two car lengths ahead. Ease it closer to slow down. You can also use WASD or the arrow keys. W accelerates, S brakes and reverses, A and D steer.

Drive right off the grid. Pass the numbered gates in order and cross the checkered line from left to right. A faster lap replaces the ghost for this track. R starts another attempt, P pauses or resumes. A run times out after five minutes.

## Draw

Press E to open the track editor. Left drag paints road and right drag erases it. Point at the road and press 0 to move the starting grid, or 1, 2, 3 to move the gates. Put the start on a horizontal straight with space to drive to the right. Give each gate a broad stretch of road and leave room at the top and bottom for timing and controls.

Ghost Run loads the included challenge from `matter://challenge/custom.png` until you save a custom drawing. Enter saves the drawing to `out/custom.png` and starts a new race. Q discards the draft. There is one custom drawing slot. Copy the PNG before replacing a design you want to keep. Press B to try the base course and C to return to your custom course.

You can also edit `out/custom.png` in Paint and press F5 in race mode to reload the active course. Use an opaque **1280 × 720** image. Start with the included PNG, use a roughly 100-pixel black brush on white, and keep four distinct colored dots inside the road.

| Ink | Role |
| --- | --- |
| Red #FF0000 | Start and finish |
| Yellow #FFFF00 | Gate 1 |
| Green #00FF00 | Gate 2 |
| Blue #0000FF | Gate 3 |

Keep markers at least 126 pixels apart. The game checks that the road connects all markers. Drive a test lap to check turn clearance. Timings live in `out/best-*.ghost` files, keyed by the road and marker positions. To challenge a friend with an existing build, share the PNG and the matching replay together.

## Build on Windows x64

The source archive includes the game, PNGs and a recorded lap. Supply your own matching CA2 build. Tested with Windows Simple at revision `707615d83e7f17e5c453207cdde5122b69d6ea31`, Visual Studio 2026 with Desktop development with C++, and the Windows SDK.

From Command Prompt in the extracted project, point the build at your already built Windows Simple directory.

```bat
build.cmd "D:\path\to\windows-simple"
run.cmd
```

For smooth play, build the Windows Simple solution in **Release | x64** first. Make sure its runtime DLLs are present beside the demo executable. Ghost Run prefers Release and falls back to Debug if only that configuration is available. Debug can pause on the first keypress while CA2 collects debugging information. To require Release, use `build.cmd "D:\path\to\windows-simple" -Release`. Use `-Debug` to select Debug explicitly.

Close Ghost Run before rebuilding. The script keeps existing drawings and replays. It can also accept a developer package containing the necessary headers under `include/app` and `include/windows`, with matching `lib/x64/Release` and `bin/x64/Release` folders or their Debug equivalents. This requires the image drawing and domain headers, the GDI+ drawing backend, WIC imaging and the Win32 window plugin. A minimal drawing-only package may lack these files.

## Follow one brushstroke

1. In `impact.cpp`, the berg view receives mouse events. `Track::stroke` in `race.cpp` fills in the pixels between consecutive points. The view reuses the full-size drawing, updating the affected region as the brush moves. Enter encodes that original drawing as a PNG with CA2 imaging.
2. `readTrack` asks CA2 to load that file with caching disabled. It maps the image and reads each pixel. Dark pixels and the colored markers become road. A marker's center gives the gate location.
3. `paintCoast` in `coast.cpp` measures distance from the painted road to generate the island. The view resizes the background once per window size and uses draw2d to paint the cars and timing display over it.
4. `Race::step` advances the car in 1/120-second increments, checks the same road pixels for collisions and stores each position and heading. CA2 file services save the fastest lap. On the next run the view draws the matching sample from that file.

The handling, landscape and replay logic are original C++ game code. CA2 supplies the application, window, input events, graphics, image operations and file access. This example targets Windows and writes BGRA image rows for the tested backend.
