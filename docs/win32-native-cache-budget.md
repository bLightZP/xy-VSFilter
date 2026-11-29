# Win32 native subtitle cache and the Steins;Gate whiteboard

In build 3.2.1.980, an explicit 8192 MiB cache setting gave the 32-bit native renderer a byte limit of `SIZE_MAX`. The setting bypassed the smaller automatic budget. As the whiteboard moved and grew, the cache retained large overlays and output bitmaps for positions that the script would never use again. These allocations shared the player's limited virtual address space with the video renderer and UI.

XySubFilter now applies the same ceiling to automatic and explicit requests in a 32-bit process. The ceiling is the smallest of 511 MiB, one quarter of physical memory, and one quarter of the virtual address space available when the filter starts, rounded down to whole MiB. If Windows cannot provide memory information, the ceiling is 128 MiB. Zero still disables retention. The filter preserves the requested preference so a 64-bit process can honor its full value.

The filter calculates the ceiling at startup and applies the byte budget at startup and on live option changes. The existing native eviction loop trims retained output bitmaps and overlays. Frames still held by a consumer, temporary allocations needed to draw the current subtitle, and the rest of the player have separate lifetimes.

## Validation setup

The control was the released Win32 XySubFilter 3.2.1.980 DLL. The candidate used the same Debug/LOCAL Zoom Player, internal Win32 engine, LAV filters, MPC Video Renderer, 2560 × 1440 fullscreen output, and an isolated profile set to 8192 MiB. Playback ran on an undisplayed desktop. Each run checked the active filter module and selected the embedded English Steins;Sub Signs/Songs track from episode 6. Playback started at 14:51, crossed the whiteboard at 14:58–15:08, then opened the control overlay and the media library.

The 1080p standalone renderer compared subtitle bitmap counts, positions and pixel hashes against the released benchmark across the whiteboard transition and a dense animated end-credits sequence. A separate 1440p run used the same renderer executable for both policies, comparing the old unlimited budget with the effective 511 MiB budget. Timing runs used a pinned CPU, separate processes, alternating order and disabled pixel hashing.

## Off-screen playback results

| After the whiteboard | Released 3.2.1.980 | Fixed Win32 DLL |
| --- | --- | --- |
| Private process memory, three runs | 2.01–2.08 GiB | 0.96 GiB |
| Free virtual address space, three runs | 1.42–1.49 GiB | 2.52–2.56 GiB |
| Both overlay and library opened and painted | 1 of 3 runs | 3 of 3 runs |
| Video renderer dropped frames during the measured interval | 17, 35, 33 | 42, 18, 12 |

On the release, the library missed its eight-second opening deadline once, and the overlay missed its six-second deadline on another run. The final DLL produced a populated library capture each time and the player closed normally. The original all-white library was not captured. The live frame counters varied enough to warrant a separate measurement of subtitle render time.

At 1440p, all 271 frames matched. Across four runs per policy, median total subtitle render time was 6.79 seconds with the old budget and 6.81 seconds with the fix (+0.27%). Both recorded 3,081 overlay hits from 3,570 lookups. The bitmap cache received 238 lookups with zero hits in either case. It finished with one retained bitmap under the new budget and 64 under the old budget.

At 1080p, the Win32 and x64 builds each matched all 271 whiteboard frames and all 126 end-credits frames from the release. With an 8192 MiB request, the runner reported 511 MiB effective on Win32 and 8192 MiB on x64. Median Win32 render time over four runs went from 4.04 to 4.02 seconds on the whiteboard and from 2.34 to 2.26 seconds on the credits.

## Regression coverage

- The capacity test checks smaller memory and address-space limits, automatic sizing, zero, explicit settings on both sides of the old 32-bit conversion boundary, 8192 MiB and `INT_MAX`. [Capacity test](../test/benchmark/render_subtitles.cpp)
- The actual-DLL test loads a saved zero budget, changes the setting during a moving subtitle, checks bitmap retention and visibility, and reads back the original preference. The existing 128-slot native queue contract also exercises the modified filter. [DirectShow tests](../test/benchmark/queue_contract.h)

All three contracts passed against the Win32 and x64 builds.
