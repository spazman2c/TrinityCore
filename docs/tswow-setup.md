# TSWoW Setup

TSWoW is not a drop-in plugin for this checked-out TrinityCore binary. It is a TypeScript modding framework with its own TrinityCore fork, build pipeline, install directory, module layout, and generated databases. The safe setup for this repo is side-by-side:

- `.tswow/source` holds the pinned upstream TSWoW source.
- `.tswow/build` holds generated build artifacts.
- `.tswow/install` holds the runnable TSWoW install.
- `tswow/modules/nightscape` is tracked in this repo and symlinked into `.tswow/install/modules/nightscape`.

This lets us start writing future TypeScript modules without replacing the current customized C++ server until we intentionally migrate or port features.

## Current Pin

- TSWoW ref: `build-0be091e`
- Upstream release: `Repack #0be091e`
- Release date: March 8, 2026
- Upstream repo: https://github.com/tswow/tswow

## Prerequisites

TSWoW currently documents Node `20.18.0` for source builds. This machine was on a newer Node when the setup was added, so use nvm before building:

```sh
cd tswow
nvm install
nvm use
```

TSWoW's Linux build path is documented for Ubuntu 22.04 and is marked limited/experimental upstream. macOS may work for parts of the toolchain, but expect the full core build to be more reliable on Ubuntu or Windows.

## First-Time Setup

Start local MySQL and create the TSWoW development user:

```sh
./scripts/start-mysql.sh
./scripts/create-tswow-db-user.sh
```

Bootstrap the side-by-side workspace:

```sh
TSWOW_CLIENT_PATH="/absolute/path/to/World of Warcraft 3.3.5a" ./scripts/setup-tswow.sh
```

For a quick source/config/module scaffold without pulling large submodules:

```sh
./scripts/setup-tswow.sh --no-submodules
```

Build TSWoW from the pinned source:

```sh
cd .tswow/source
npm install
npm run build-interactive
```

Inside the TSWoW prompt, use:

```text
build full
```

The full build compiles TSWoW's TrinityCore fork and can take a long time.

## Running TSWoW

After the install has been generated:

```sh
./scripts/tswow.sh server-mode
```

The wrapper runs from `.tswow/install`. Use TSWoW prompt commands such as:

```text
list modules
build datascripts
build livescripts --transpile-only
```

## Database Isolation

The setup uses a separate MySQL user:

```env
MYSQL_TSWOW_USER=tswow
MYSQL_TSWOW_PASSWORD=tswow
TSWOW_DATABASE_PREFIX=nightscape_tswow
```

TSWoW creates its own databases using `Database.Prefix`, dataset names, and realm names. Do not point TSWoW directly at the live `auth`, `characters`, or `world` databases unless we are doing an explicit migration rehearsal with backups.

## Migration Notes

The current repo has substantial custom C++, SQL, DBC, and client patch work. Upstream TSWoW migration guidance recommends moving an existing TrinityCore fork into a fresh TSWoW fork rather than merging TSWoW into an existing source tree. For NightScape, the likely migration order is:

1. Keep the current server running from this repo.
2. Use `tswow/modules/nightscape` for new TypeScript experiments.
3. Port SQL/DBC/client-data work into TSWoW datascripts when it is worth making content reproducible.
4. Keep gameplay behavior in server systems or TSWoW livescripts; do not reintroduce a NightScape gameplay AddOn under `Interface/AddOns`.
5. Port compatible C++ scripts or rewrite them as TSWoW livescripts module-by-module.
6. Only replace the runtime server after a dedicated migration branch proves accounts, realm boot, DBC/client patches, and custom gameplay scripts.

Useful upstream docs:

- https://tswow.github.io/tswow-wiki/install/
- https://tswow.github.io/tswow-wiki/install/compiling-linux/
- https://tswow.github.io/tswow-wiki/migrating/
