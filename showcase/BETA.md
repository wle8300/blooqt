# 1.0-beta release checklist

**Release requirement** — All 20 apps in the [demo guide](README.md), including Cabin climate and Signal Studio, must run against BloodQt 1.0-beta before the announcement.

[Framework roadmap](../ROADMAP.md) · [Platform checks](../docs/platforms.md)

Preferences is a separate desktop acceptance test. The Mac announcement depends on the 20 showcase workflows. New platform previews can ship independently.

## Preview baseline

This preview uses Phase 7 (0.7) and a dedicated launcher. Its results apply to that build. The current local bundle is ad hoc signed. Distribution signing, notarization and the final rehearsal on beta hardware are pending.

| Check | Preview coverage |
| --- | --- |
| Blood model and framework | 70 native tests, zero lint findings |
| [Software rehearsal](tests/showcase.hpp) | All 20 screens at 1120 × 736 and 896 × 589. Complete a sequence, save, restore to a fresh instance, leave, reopen and reset. Check edge swipe and drawing gestures. |
| [Metal rehearsal](tests/metal.mm) | All 20 screens on one offscreen render target with animations enabled. Compare menu and direct entry, check a visible response and restart. Sample intermediate animation frames for Cabin, Signal Studio and Easing explorer. |
| Package | Compare the packaged menu and direct Pixel editor entry with software captures. Validate the app signature. |

The tests compare Blood drawing commands and text exactly after reset. Qt software rendering may round a color channel by one level at the right edge of a repainted tile. The check accepts up to 128 such pixels and requires identical drawing commands. The Metal check permits one channel level of rounding at up to 256 pixels per frame. The tests exercise representative paths. They do not measure display latency or establish device compatibility.

## Before announcing the beta

- [ ] Record the actual beta revision, compiler, Qt version, macOS version and presentation hardware.
- [ ] Share the beta framework and host with the root workspace, or generate a reproducible copy and check it for drift. Port the vector board, input regions, brush gestures, local session storage and presentation controls. Keep the expanded Cabin and Signal Studio workspaces. Update the bundle version.
- [ ] From a clean checkout, run `./bootstrap.sh` and [the rehearsal](tests/rehearse.sh). Keep the log. Verify all 20 named screens and investigate any differences in the new captures.
- [ ] Perform the [full gesture list](README.md) on the presentation hardware. Check the minimum size, touch accuracy, glare, reduced motion, recovery after disconnects and rapid switches between apps. Review every screen for real workflows, readable type, mis-taps, alignment, recovery and meaningful empty states. Verify the session can be reopened on the intended device.
- [ ] Rebuild the [overview](media/showcase-overview.png) from that release. Confirm the demo labels distinguish simulations from live integrations.
- [ ] Verify the intended distribution signature, notarization and included runtime notices. Test a fresh copy of the exact release archive on the target Mac.
- [ ] Record the release archive checksum and final sign-off. Keep the beta announcement on hold if any of the 20 workflows fails.
