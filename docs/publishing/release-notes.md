# Hyperdrones 0.2.0

Choose what the mod costs in each save: Standard, Early game or Free. Beta: keep a backup of your saves.

## New

- **Research and build costs:** a setting under pause menu > **Mod Savegame Settings**. It applies straight away, to every player.
- **Standard:** the same costs as before. This is the default.
- **Early game:** parts you can make much sooner. For example, a Mk.1 port costs 20 Modular Frame, 20 Motor and 100 Steel Beam, and a drone half that. [All the Early game costs](https://github.com/josh-tf/hyperdrones#readme).
- **Free:** no parts needed. Research is still done in order.

Dismantling gives back what a building costs at the time, not what you paid. ContentLib patches apply on Standard.

## Fixed

- **Recipe and research changes from other mods:** Hyperdrones set its own costs after ContentLib had applied its patches, so yours were overwritten. They now stay.

## Install

Download the zip for your platform (`Hyperdrones-0.2.0-Windows.zip`, `-WindowsServer.zip` or `-LinuxServer.zip`) and extract it into `FactoryGame/Mods/Hyperdrones`. `Hyperdrones-0.2.0.zip` holds all three, for mod managers. It isn't on ficsit.app yet.

Built for Satisfactory 1.2.6 with SML 3.12.1. Use the same mod version on the server and every client.
