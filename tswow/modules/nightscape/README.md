# NightScape TSWoW Module

This is the tracked NightScape module that `scripts/setup-tswow.sh` symlinks into `.tswow/install/modules/nightscape`.

Use this module for future TSWoW TypeScript:

- `datascripts/` for SQL/DBC/client-data generation.
- `livescripts/` for reloadable server behavior.
- `assets/` for data/media files that should package into MPQs. Do not use this module to recreate a gameplay AddOn under `Interface/AddOns`; gameplay should live in server systems, datascripts, or livescripts.
- `shared/` for code shared between endpoints.

Generated TSWoW files are ignored in this module so the source TypeScript stays reviewable.
