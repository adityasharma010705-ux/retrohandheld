# microSD card swapping

The current candidate uses Retro-Go's storage subsystem as the sole owner of
`/sd` and its SDSPI bus. Do not mount the card a second time through the
standalone SDSPI adapter while Retro-Go is active.

## Supported software sequence

The storage service now exposes:

- `rh_storage_eject(&launcher)`
- `rh_storage_remount_and_scan(&config, &launcher, &rom_count)`

The intended launcher workflow is:

1. Exit the running game and return to the launcher.
2. Close every ROM, save, save-state, and file-browser handle.
3. Call `rh_storage_eject()`. It clears the in-memory ROM catalog, commits
   pending storage work, and asks Retro-Go to unmount the filesystem.
4. Only after eject reports success, remove the card and insert the replacement.
5. Call `rh_storage_remount_and_scan()`. It mounts through Retro-Go, creates
   missing standard folders without formatting, and refreshes the ROM catalog.
6. If mount fails, keep the launcher in a storage-error state and allow a
   controlled retry. Do not access `/sd` until the next successful mount.

## Important limitations

- There is no card-detect switch in the current wiring map. This is an explicit
  software eject/remount flow, not automatic hot-plug detection.
- Never pull the card while a game or file operation is active. FAT filesystem
  metadata can be corrupted by surprise removal.
- The launcher must call eject only after all open file handles are closed.
- This source-level lifecycle has not yet been tested with a physical card or
  on-device repeated swaps. Hardware runtime remains disabled pending wiring
  and electrical confirmation.
- The storage service never formats the card on mount failure.
