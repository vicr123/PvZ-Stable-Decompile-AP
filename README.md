# Plants vs. Zombies: Game of The Year Edition Archipelago Setup Guide

# Requirements
- A legally obtained copy of Plants vs. Zombies: Game of The Year Edition (Steam, EA launcher, disc version all should work).
- [The Plants vs. Zombies apworld](https://github.com/dannybonz/replanted_archipelago/releases/latest)
  - The apworld is maintained by dannybonz, both GOTY and Replanted use the same apworld!

# Setting up the Randomizer
**To set up Archipelago and host a multiworld, refer to the [Official Archipelago Setup Guide](https://archipelago.gg/tutorial/Archipelago/setup_en)** \
For the client, you have two choices how you obtain it:
1. Download the latest client from the [releases page](https://github.com/vicr123/PvZ-Stable-Decompile-AP/releases/latest) (Recommended, might not have the latest hotfixes).
2. You log into Github and download the latest from the project's [actions page](https://github.com/vicr123/PvZ-Stable-Decompile-AP/actions) (Always has the latest fixes).

The following steps are the same, no matter what you choose in the last step:
- Download the zip file appropriate to your system (32 bit: Win32, 64 bit: x64) to your chosen directory
- Extract the contents to a directory of your choice.
  - **Do not replace the files from your original PvZ: GOTY install.** This mod is a completely seperate version, and will not overwrite any data from your installed copy of PvZ: GOTY.
  - If you are updating the mod, you should overwrite the old files from the mod with the new files.
- Now open `PlantsVsZombies.exe` from the extraction to launch the Archipelago Mod! **(Not from Steam!)**
  - If the mod cannot find your PvZ install, it will ask for it. Find the `main.pak` file from your original copy of Plants vs. Zombies: Game of the Year edition.
  - If you want to use the assets from a specific copy of PvZ, copy the `main.pak` file and `properties` folder from your PvZ install into the folder with the rest of the unzipped mod files.

# Playing the Randomizer
- After launching the game and choosing to start Adventure mode, you'll be prompted to enter your multiworld information.
- If you would like to continue at a later point, simply just reconnect to the room you previously played.

# Troubleshooting
If you need further help, join the [Archipelago Discord](https://discord.gg/archipelago) and visit the `#plants-vs-zombies-goty` 
channel in the `Custom Games N-Z` category. \
Depending on your issue you should contact the following developer (these are their discord names):
- If you have **client related issues** contact Victor Tran.
- If you have **apworld related issues** contact Bonzorio (PvZ/K-On! AP Dev).

# About this implementation
This client was built upon a [stable decompilation](https://github.com/InLiothixi/stabledecompile) project of 
Plants vs. Zombies: Game of The Year, made by InLiothixi.
If you would like to build the client yourself, refer to the [guide](BUILD.md) 
found in the project's repository. 
