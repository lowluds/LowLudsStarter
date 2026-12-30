# Frame Inspector

Find the draw call that hides part of a moving needle. Pause the gauge, step through five drawing layers and change the paint order. The crosshair shows where the app samples the image.

## Run on Windows

Use Visual Studio 2026 with Desktop development with C++, a Windows SDK, and matching CA2 Debug x64 developer files. Open PowerShell in the extracted folder. Replace the example path with your developer package or built Windows Simple checkout.

~~~powershell
.\build.cmd "C:\dev\windows-simple"
Set-Location .\out
.\FrameInspector.exe
~~~

A prebuilt package can have headers in `include\app` and `include\windows`, import libraries in `lib\x64\Debug`, and runtime DLLs in `bin\x64\Debug`. This is the layout used to test the example. A compatible Windows Simple checkout can supply those files directly after a Debug x64 build. The sample includes only its own source and build script. Keep matching CA2 DLLs, providers and their dependencies together.

## Reproduce the recording

1. Wait until the gauge reads between **60% and 75%**. Click the dial to pause. A dark arc covers the middle of the glowing needle.
2. In **Paint order**, select **03 Needle**. The pixel under the crosshair is orange. Select **04 Aperture**. The pixel turns blue-grey.
3. Select **Separate layers**. The dial tilts and the five parts move apart. The aperture sits above the needle.
4. Select **Bring needle forward**. The needle now draws after the aperture. The crosshair turns orange again.
5. Select **Export PNG** to save a 1920 × 1080 snapshot in the working directory. The app chooses the next free filename starting with `frame.png`. Select **Resume** to watch the corrected sweep.

## How it works

| Function in impact.cpp | What to look for |
| --- | --- |
| `application::init_instance` | Registers the document, frame and view with the factory. The berg document template opens the window. |
| `view::on_create` and `on_click` | Request a redraw on a timer and convert a click from host to view coordinates. |
| `view::paintLayer` | Uses aura draw2d ellipse and polygon calls. The separated view projects the same geometry at five different heights. |
| `view::sample` | Replays each layer into a CA2 image, releases the graphics lease, maps the pixels and reads the same coordinate each time. The color chips show the result of each step. |
| `view::layer` | Swaps the needle and the aperture to fix the draw order. The shape and colors stay the same. |
| `view::_001OnDraw` | Paints the visible frame and creates the export image. The Windows test used draw2d_gdiplus and imaging_wic. |

The sample records its own five drawing steps. The probe follows a point 110 design units along the needle and samples the flat composition, even during the separated view. It cannot inspect other programs. Pixel values can vary with needle angle and antialiasing.
