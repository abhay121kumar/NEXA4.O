# The interface, rebuilt after the owner used it

Written 2026-09-08, after the owner ran the installed application and sent a screenshot.

## What was wrong, in their words and in mine

> "how bad ui it look, 1% not user friendly, even it come with full screen to close this application i need to close
> from the task manager"

Both complaints were exactly right, and the screenshot showed a third fault I had never seen because I had only ever
looked at the interface through automated captures at 1280×720.

1. **Widgets, not an interface.** Every control was stacked in one column down the left, each one stretched to the
   full width of the screen. The column was written as a 360-pixel box, but a box inside a slot that fills is
   stretched by that slot: `WidthOverride` sets a desired size, and a filling parent overrides desire. So a panel
   meant to be a narrow dock spanned 1920 pixels with 1600 pixels of nothing beside each control.
2. **No way out.** Started with no arguments the application asked for a resolution larger than the desktop, and
   Unreal answered with a borderless window exactly the size of the screen. No title bar, no close button, nothing
   in the interface offering to close it. The task manager was the only way out. That is not a rough edge, it is a
   trap.
3. **An engine warning printed across the picture.** Three directional lights of equal priority made the renderer
   print "competing to be the single one used for forward shading" over the middle of the viewport, in orange.

## What the interface is now

Three places, so a person always knows where to look:

- **A strip along the top** — the name, what is happening now ("Finished: 6 parts."), and two buttons: *Window*,
  which leaves full screen, and *Close*, in red, which closes the application.
- **A panel down the left**, 400 pixels wide and no wider — *Parts* (find a part, the tree of parts, and Only this /
  Show all / Go to), *What this is* (the description, with the Technical toggle), *What it is made of*, and
  *What you asked for*. Each is a card with a heading and a rule, on a near-black translucent ground.
- **A bar along the bottom** — Play and the timeline and *Pull apart* on the left, the one box you talk to in the
  middle with *Take back* and *Put back* beside it, and the four viewpoints on the right.

The middle is left empty on purpose: that is where the thing being made is.

Text is one step larger than Slate's defaults throughout, expressed through a single function so the whole interface
moves together. Colour is used for meaning and nothing else: an accent amber for what was answered, a red for a
refusal, three weights of grey for how much a piece of text matters.

## Leaving the application

- The window now fits the desktop it is on: the drawing area is the work area less 80 by 100 pixels, capped at
  1600×900, so the frame and title bar are always on screen. Measured on this machine: a 1216×611 window at (32, 19)
  on a 1280×720 screen, title bar visible, close button present. Before the fix the same machine gave a 1040×679
  window at (120, −15) — the title bar fifteen pixels above the top of the screen.
- **Escape** closes it. While a sentence is being typed, Escape only leaves the box, so a half-typed thought does not
  close the application; pressed again it closes.
- The **Close** button in the top strip does the same.
- Full screen is still available: the *Window* button toggles it, and `-fullscreen` on the command line asks for it.

## What was deliberately not touched

The interface draws and nothing else. Every question it asks goes through the projection subsystem, and every change
goes back through it. Checked, not assumed:

- no file under `libs/` was modified during this work (`find libs -name "*.hpp" -mmin -180` — nothing);
- the changed files are `apps/studio/Source/NexaStudio/{NexaStudioPanel.h,NexaStudioPanel.cpp,NexaPlayerController.h,
  NexaPlayerController.cpp,NexaStudioGameMode.cpp}` and two config files;
- the one-way dependency contract holds: 78 files, 0 violations;
- all 21 in-engine checks pass, unchanged, after every step;
- the 20 native suites pass unchanged.

## Still rough

- The package is a Development build: started from a terminal it prints its log there, and its title bar says
  "(64-bit Development PCD3D_SM5)". A Shipping build would be quiet and would say only the name.
- The cards in the left panel are fixed heights; on a very small window the lower cards can be tight.
- There is no keyboard shortcut list in the interface itself; the shortcuts are in tooltips.
