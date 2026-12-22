# True Nature · Water

This layer animates the waterfall and sheltered bay in the original sepia print. The paper, mountains, shoreline, trees and central emblem remain stationary. No image downloads, video decoder or network requests are required by this layer.

## Playback

The music player bundles `water.js` with the artwork and song controls. Call `createWater(image)` once. The functions can start before the cover finishes decoding because they draw directly in the 2904 × 1080 coordinate space of the print.

Each visible frame, clear the two transparent canvases and call the matching function with a context transformed into the coordinates below. Use the recording's current time in seconds for `t`.

| Function | Left | Top | Width | Height |
| --- | ---: | ---: | ---: | ---: |
| `sea(ctx, t, cue)` | 320 | 600 | 2584 | 305 |
| `falls(ctx, t, cue)` | 500 | 430 | 380 | 310 |

The sea combines two crossing waves with a slower wash along the beach. The waterfall follows the arc of the cliff lip, accelerating into fine spray and spreading rings. At rest the strokes are transparent. They fade in over the first 380 ms of the song.

The companion lyric clock supplies `cue.swell`, `cue.glint` and `cue.flow` from zero to one. These vary the height of the wavelets, reflected light and strength of the waterfall independently. Their timing never changes the phase of a wave, so seeking and replaying reproduce the same motion.

Run `node --test water.test.cjs` for the drawing, timing and placement checks.
