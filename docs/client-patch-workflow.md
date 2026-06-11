# Client Patch Workflow

Private Server X client data and media are delivered through `downloads/patch-X.MPQ`. The locale patch is delivered through `downloads/patch-enUS-X.MPQ`, but active custom login and character-creation GlueXML overrides are intentionally disabled for now because stock 3.3.5 clients reject modified `Interface/GlueXML` during login. Players should not install custom NightScape UI or gameplay logic as loose files under the client's `Interface/AddOns` folder.

The active locale patch should stay lean. It should contain loading-screen DBC/media only, not login-screen movies, login background replacements, or character-screen GlueXML. Login media caused severe login/character-screen lag on some clients, so it is preserved outside the active patch.

The preserved custom login/create work is stored in:

```text
downloads/disabled-gluexml-overrides
downloads/disabled-login-media
```

Do not move those files back into `downloads/patch-enus-x-stage/Interface/GlueXML` until we have a verified executable patch that truly allows modified GlueXML to load, not just one that suppresses the error modal.

The staging directory is the source of truth:

```sh
downloads/patch-x-stage
```

Repack and verify the MPQ with:

```sh
scripts/repack-client-patch.sh
```

The script packs `downloads/patch-x-stage` into `downloads/patch-X.MPQ`, extracts every staged file from the new MPQ into a temporary directory, byte-compares each extracted file against the staged source, and prints the final SHA256 checksum.

For locale media changes, also build and install:

```text
downloads/patch-enUS-X.MPQ -> Data/enUS/patch-enUS-X.MPQ
```

The launcher installs both MPQs and also mirrors the locale MPQ to `Data/enUS/patch-enUS-4.MPQ` to cover clients that prefer numeric locale patch names.

After the login-media performance fix, players who already installed older patches should run launcher Repair Client once. Repair overwrites both `Data/enUS/patch-enUS-X.MPQ` and the numeric mirror `Data/enUS/patch-enUS-4.MPQ`, then clears `Cache`, preventing stale login-screen media from remaining active.

NightScape gameplay must not ship as a gameplay MPQ AddOn. The core loop is implemented by server systems, gossip menus, chat commands, SQL/DBC data, and future TSWoW module work. The gameplay MPQ should contain client data and media such as:

```text
DBFilesClient/*.dbc
Interface/Icons/*.blp
Interface/Glues/LoadingScreens/*.blp
Interface/PrivateServerX/Art/*
```

The packer rejects any staged `Interface/AddOns` directory. Do not override Blizzard's built-in UI addons for custom panels; stock 3.3.5 clients can reject patched Blizzard addon files as corrupt. Do not put custom files under `Interface/FrameXML` unless the executable patch and TSWoW/client build path explicitly own that loader chain.

## Hardcoded Gameplay Entry Points

The old patch AddOn surfaces are replaced by server-owned flows:

```text
.match role tank|healer|dps
.match queue solo [tier]
.match queue group [tier]
.match status
.match accept [proposalId]
.match decline [proposalId]
.match leave
.match list [tier] [note]
.match delist
.dungeon ready|role|status|abandon|reset
.loadout auto|status
```

Season Advisor, Training Hall, Dungeon Teleporter, Reward Broker, and Capstone Gear Armory interactions should open gossip menus directly. Patch assets may make those systems look better, but core gameplay should continue to work from the server without a client AddOn.
