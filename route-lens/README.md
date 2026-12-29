# Route Lens

Check the links in a Netnode landing page while you edit it. Click a branch to see the line and expected local file. Use Up and Down to move through the list. Click Rescan or press F5 after saving.

## Build on Windows x64

Install Visual Studio 2026 with Desktop development with C++ and a Windows SDK. Use a matching CA2 Debug x64 developer package or a built Windows Simple checkout. This archive includes only the example. The package path in the video is an example.

From Command Prompt in this directory, replace the path with your package folder.

    build.cmd "..\ca2-sdk"
    run.cmd

The package layout uses include\app, include\windows, lib\x64\Debug and bin\x64\Debug. Include the runtime plugins, including draw2d_gdiplus and windowing_win32. For a built checkout use build.cmd "D:\path\to\windows-simple" instead. Close the app before rebuilding.

## Repeat the video

1. Run the included sample with run.cmd. Select the orange /example/ link. Its target is missing locally.
2. Open sample\index.ds in a text editor. On line 6 change /example/ to /examples/ and save. The real folder has the final s.
3. Click Rescan. All five links should match files. Undo that letter to repeat the demo.

## Check your own page

    run.cmd "D:\my-site\doc" "https://example.org"

Choose the directory containing index.ds. The optional second argument also accepts links with this exact origin, without a trailing slash. The app reads local files only. It never runs scripts, sends requests or edits the page.

Route Lens scans a single page for simple quoted anchor hrefs. It strips query strings and fragments. It checks /path/ and /path against path/index.ds, and paths with extensions against the named file. Missing locally means that this test could not confirm a file. Shared folders, server rewrites, case differences, generated links and partial checkouts can change the result on a server.

This is a small text scanner. It skips comments, script blocks delimited by <? and ?>, other origins, relative links and unsupported paths. Use simple ASCII names without spaces. The skipped count covers recognized hrefs filtered out by path rules. The scanner is limited to 1 MiB of source and 256 matches. Use trusted local folders.

## Follow one link through the code

- routes.cpp uses standard C++ to locate each anchor and test its file. routes.h holds the source line, target and result in Link.
- application.cpp registers a berg document, frame and view in init_instance. The view in impact.cpp calls scan on creation and on rescan.
- In _001OnDraw, branch uses Link.found to choose cyan or orange. A timer schedules redraws. oval uses draw2d to paint each moving dot. The motion illustrates the link direction.
- on_click converts the mouse position to layout coordinates and updates the selected row. Try changing warningInk and rebuilding to see the effect.
