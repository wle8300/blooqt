# blooqt Showcase · Embedded interfaces

[Launcher](Run.command) · [Overview](media/showcase-overview.png) · [Walkthrough](media/tour.mp4) · [Beta checklist](BETA.md)

This Phase 7 preview includes 20 interactive applications with separate Blood models and views in one Qt Quick window. The local build runs on Apple silicon with macOS 15 or later.

## Run from source

From this directory on an Apple silicon Mac with Apple command line tools installed, run `./bootstrap.sh` and then `./Run.command`. The launcher builds the local app on first use.

## Present a workspace

- Double-click **Run.command**, select an app in the [library](media/metal/menu.png) and tap **Present** to hide the library controls.
- Swipe down from the top edge to reveal the toolbar. On macOS, Command-Return toggles presentation, Command-Left and Command-Right change apps, and Escape returns to the library.
- Start directly on the lighting panel at 1120 × 644 with `./Run.command --present 12` from this directory. Use `./Run.command --demo 12` to include the toolbar. The numbers below work for both commands.
- **Library** keeps your work. **Restart** immediately resets the selected app, including its history and presets.
- The packaged app saves one local file, `bloodqt-workspace-07.json`, in its application data directory on normal quit. It restores the app models at the next launch. Run `BQT_EPHEMERAL=1 ./Run.command --present 12` for a temporary session. Running multiple copies at once can overwrite the saved session.

The apps use local data. No controls connect to a vehicle, building, payment system or outside service. Tickets and receipts have no monetary value. Signal Studio and Mixing desk are visual instruments with no audio output. Print proof uses procedural artwork. The Mac preview has not been tested on a target embedded device.

## Workflows

Select an application name for its opening view. The next screenshot shows the result of the automated sequence. The exercises include additional features for a live presentation.

| No. | Application | Exercise | In use | Source |
| --- | --- | --- | --- | --- |
| 01 | [Cabin climate](media/metal/01.png) | Change the fan and warm the passenger seat. Try the purifier. Cancel defrost to restore the previous intake settings. | [View](media/metal/flow-01.png) | [Blood](examples/showcase/cabin.blood) |
| 02 | [Signal Studio](media/metal/02.png) | Capture a reference, select a square wave, check harmonics in Spectrum and drag the cursor in Scope. | [View](media/metal/flow-02.png) | [Blood](examples/showcase/gallery.blood) |
| 03 | [Lap telemetry](media/metal/03.png) | Select a lap and a reference. Scrub through the sector splits and compare cumulative time. | [View](media/metal/flow-03.png) | [Blood](examples/showcase/telemetry.blood) |
| 04 | [Mixing desk](media/metal/04.png) | Balance the master bus after an overload. Open a channel strip to adjust pan and EQ, then save a scene. | [View](media/metal/flow-04.png) | [Blood](examples/showcase/mixer.blood) |
| 05 | [Easing explorer](media/metal/05.png) | Compare linear and eased motion, inspect velocity and step through a curve frame by frame. | [View](media/metal/flow-05.png) | [Blood](examples/showcase/easing.blood) |
| 06 | [Color mixer](media/metal/06.png) | Tune an RGB or HSL channel, choose a harmony, check text contrast and save a swatch. | [View](media/metal/flow-06.png) | [Blood](examples/showcase/palette.blood) |
| 07 | [Pixel editor](media/metal/07.png) | Draw a continuous stroke, mirror the brush, flood a region and undo. Hide the foreground to inspect the backdrop. | [View](media/metal/flow-07.png) | [Blood](examples/showcase/pixels.blood) |
| 08 | [Type specimen](media/metal/08.png) | Type a custom specimen, pin settings for comparison and open the weight matrix. | [View](media/metal/flow-08.png) | [Blood](examples/showcase/typekit.blood) |
| 09 | [Pattern press](media/metal/09.png) | Rotate a single tile, mirror the arrangement and compare a saved proof. | [View](media/metal/flow-09.png) | [Blood](examples/showcase/poster.blood) |
| 10 | [Print proof](media/metal/10.png) | Move the crop, check print resolution and compare frames in different lighting. | [View](media/metal/flow-10.png) | [Blood](examples/showcase/framing.blood) |
| 11 | [Solar home](media/metal/11.png) | Set the reserve, change the weather and inspect the next 24 hours of projected grid use. | [View](media/metal/flow-11.png) | [Blood](examples/showcase/solar.blood) |
| 12 | [Room lighting](media/metal/12.png) | Select Cinema, tap the kitchen on the floor plan and adjust brightness. Save a scene in Automation. | [View](media/metal/flow-12.png) | [Blood](examples/showcase/lights.blood) |
| 13 | [Greenhouse](media/metal/13.png) | Run an irrigation cycle, fit the next plan to the water left and refill the tank. | [View](media/metal/flow-13.png) | [Blood](examples/showcase/greenhouse.blood) |
| 14 | [Parcel dispatch](media/metal/14.png) | Try a wrong lane and correct the dispatch. Undo the last scan in the manifest. | [View](media/metal/flow-14.png) | [Blood](examples/showcase/parcels.blood) |
| 15 | [Sprint Board](media/metal/15.png) | Move a task, reassign it and tick its checklist. Compare the board and list views. | [View](media/metal/flow-15.png) | [Blood](examples/showcase/sprint.blood) |
| 16 | [Daybreak Coffee](media/metal/16.png) | Customize a flat white, add it to the order, accept cash and verify change. | [View](media/metal/flow-16.png) | [Blood](examples/showcase/cafe.blood) |
| 17 | [Coast Rail](media/metal/17.png) | Choose a route, class and seat preference. Review the trip and issue a local ticket. | [View](media/metal/flow-17.png) | [Blood](examples/showcase/rail.blood) |
| 18 | [After Dark Cinema](media/metal/18.png) | Choose seats, add refreshments and reserve. Start a new booking to verify those seats remain locked. | [View](media/metal/flow-18.png) | [Blood](examples/showcase/cinema.blood) |
| 19 | [Courtside](media/metal/19.png) | Score a basket, record a foul, inspect the play log and switch to the spectator display. | [View](media/metal/flow-19.png) | [Blood](examples/showcase/score.blood) |
| 20 | [Pantry](media/metal/20.png) | Scale portions, create a shopping list, follow a recipe and switch dishes. | [View](media/metal/flow-20.png) | [Blood](examples/showcase/recipe.blood) |

## Build and verify

The local bundle includes the Qt runtime. Building from source requires Apple command line tools. Bootstrap prepares a private cache with Blood 0.0.28 and Qt 6.10.2.

```sh
./bootstrap.sh
./tests/rehearse.sh
```

- The rehearsal runs native tests and [software checks](tests/showcase.hpp) at two sizes. It verifies saved models in fresh instances, swipe navigation and undoing a continuous brush stroke. Tests use temporary data.
- The [Metal test](tests/metal.mm) runs all 20 [sequences](tests/cases.hpp) in one offscreen window with animations enabled. It requires Mac GPU access and sends no input to the desktop.
- Use `./tests/rehearse.sh --tour` to encode the walkthrough and [contact-sheet.sh](tools/contact-sheet.sh) to regenerate the overview. These optional exports require FFmpeg. The silent 30 fps walkthrough uses a fixed animation clock and rings to show taps. It does not measure display speed.
- `./build.sh showcase` creates the ad hoc signed `build/Showcase.app`. `./Run.command --check` renders its menu offscreen.
- The [router](examples/showcase/app.blood), [launcher artwork](examples/showcase/library.blood), application models, vectors and controls are written in Blood. The [vector API](framework/art.blood) supports scalable drawing, hit regions, continuous painting and sliders. The [Qt host](host/main.cpp) provides native rendering, keyboard shortcuts, session storage and the window. There are no QML sources.
- The showcase has a separate copy of the framework and host. Phase 7 benchmarks apply to the [original Cabin workload](../bench/README.md) in the root workspace. See [notices](notices) for runtime licenses and upstream sources.
