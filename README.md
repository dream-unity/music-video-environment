# True Nature · Environment

This repository supplies the landscape and lighting for *The Living Shore*. The camera projects a fixed coastal print onto the 2904 × 1080 frame. The sea, sky, vegetation and weather change with the recording.

| Location | Responsibility |
| --- | --- |
| `studio/draft/world.hpp`, `common.hpp`, `daylight.h` | Shared geometry, scene state, lighting cues and plate loading |
| `studio/draft/lens.h`, `print.hpp`, `cover` | Projection, restored mountain detail and poster generation |
| `studio/draft/light.hpp`, `fronts.hpp`, `water.h`, `plants.hpp` | Atmosphere, clouds, waves and botanical motion |
| `studio/draft/*.png`, `studio/night/`, `assets/` | Coastal and terrain plates, night sky, source print and legacy print |

## Motion while buffering

Edit `studio/draft/standby.css` for the reflected glints and waterfall spray shown over the still image. Run `node standby.cjs` from the assembled draft to refresh the player bundle or `node standby.cjs --check` to verify it. The cover command also refreshes the bundle. All motion stops when the film takes over or the viewer disables motion.

## Building the film

Use the [music-video studio](https://github.com/dream-unity/music-video/tree/main/studio) to assemble this source with Life and Evolution. From the music-video checkout, run `python3 studio/assemble.py ../shore-build`. The build uses the commits in `studio/visuals.lock.json`. To test a new revision, update the environment pin in your local music-video checkout and assemble into a new directory. Run the motion checks before publishing.

The browser plays the finished release without fetching this repository. Keep the source paths intact and publish cover changes with their matching player hashes.
