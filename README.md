# Frickin Laser Beams - compat mods

Small Arma Reforger mods that connect [Frickin Laser Beams](https://github.com/dainbrain/frickin-laser-beams) to other mods' lasers, sensors and night vision. They are separate so the core mod keeps RHS: Status Quo as its only requirement.

| Folder | Workshop name | Needs | Adds |
|---|---|---|---|
| `IRLaserBeams_SOFLAM` | Frickin Laser Beams - SOFLAM | Frickin Laser Beams, SOFLAM Integration Core | An IR beam and target sparkle for every SOFLAM designation. NV mode of GTG devices sees IR beams, thermal doesn't; NV on the tablet's small screen shows them on that screen only. |
| `IRLaserBeams_AC130` | Frickin Laser Beams - AC-130 | SOFLAM compat, AC-130U Spooky | The gunship laser leaves from its real aperture and lights up the ground where it lands. Console TV mode sees IR beams, WHOT/BHOT don't. |
| `IRLaserBeams_GRS` | Frickin Laser Beams - GRS NVGs | Frickin Laser Beams, GRS NVGS | GRS goggles count as night vision, so beams and RHS IR dots show through them. |
| `IRLaserBeams_RVX` | Frickin Laser Beams - RVX | Frickin Laser Beams, RVX Rework by Awenzj | An IR beam and target sparkle for every RVX laser spot (A-10, AAWS pods, RVX handheld designators). A targeting pod in TV mode shows IR beams on its MFD picture only; WHOT/BHOT don't. Beams start at the aircraft's origin: the pod lens is only known on the crew's client. |
| `IRLaserBeams_WCS` | Frickin Laser Beams - WCS | Frickin Laser Beams, WCS_Armaments | An IR beam and target sparkle for WCS handheld laser designators, and an IR pointer from AH-64D / AH-6M sights to their designated target for buddy sparkle. WCS gun cameras see IR beams in day and night mode, weapon sights in night mode only (in day mode your NODs decide), thermal never. WCS thermal goggles don't. |

Each folder is one Workbench addon. All three are client-side visuals only: they read laser state the other mod already syncs, so they add no network traffic. Put them on the server's mod list so every client loads them.

SOFLAM's and the AC-130's own spotlights are left alone. They light the target; these mods add the beam you can follow back to the emitter.

## Layout

This repo's root is the Workbench addons folder (`Documents/My Games/ArmaReforgerWorkbench/addons`), so the three addon folders sit next to the core mod where Workbench finds them. `.gitignore` ignores everything else there.

## Maintenance

The compat mods read a few internals of the mods they bridge (SOFLAM lens position, GTG vision mode, AC-130 aperture and camera state, RVX pod camera, WCS active views and goggles). If one of those mods renames them, the matching compat mod stops compiling and needs a small update.

How to write another one: see "Writing a compat mod" in the core mod's README.
