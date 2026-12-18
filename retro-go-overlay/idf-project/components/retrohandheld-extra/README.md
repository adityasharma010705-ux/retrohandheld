# Additional emulator source dependency

The build workflow checks out the GPL-2.0 Retro-Go Nano-S3 fork at the immutable
commit recorded in `.github/workflows/build.yml` into this directory. It provides
the RACE Neo Geo Pocket and Oswan WonderSwan cores plus their Retro-Go frontends.

The source is fetched at build time; no emulator ROMs are included. See the upstream
repository's `COPYING` and per-core notices for licensing details.
