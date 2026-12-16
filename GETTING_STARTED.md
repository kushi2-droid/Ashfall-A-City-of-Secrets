# ASHFALL: getting started (Windows, devkitPro + mGBA + Antigravity)

1. Unzip this folder somewhere simple, e.g. `C:\dev\ashfall`.
2. Copy your final bible PDF into `docs\` and the city map JPG into `assets\maps\official_ashfall_city_map.jpg`.
3. Open the folder in Antigravity (File > Open Folder).
4. Open the **MSYS2 terminal that came with devkitPro** (Start menu: "MSYS2 MSYS" under devkitPro). Run:
       cd /c/dev/ashfall
       echo $DEVKITPRO $DEVKITARM       # should print /opt/devkitpro /opt/devkitpro/devkitARM
       pacman -S --needed gcc make      # only if "make test" later says gcc is missing
       make test                        # logic tests; expect two [PASS] lines
       make rom                         # builds build/ashfall.gba
5. Open `build\ashfall.gba` in mGBA (File > Load ROM). You should see the ASHFALL title text; press A (the X key by default) to see "Input OK".
6. If step 4 prints errors, copy them to the Antigravity agent: "make rom failed with this output. Fix it and rebuild."
7. Next: ask the agent to work stage by stage from docs (Stage 4: movement and camera, and so on).

## Telling Antigravity what to build
Open `docs/BUILD_PROMPTS.md`. Paste the "Shared header" plus ONE stage prompt into the agent, test the result in mGBA, then do the next stage. Or type `/ashfall-next-stage` and the agent picks the next stage itself using `docs/PROJECT_STATUS.md`.
