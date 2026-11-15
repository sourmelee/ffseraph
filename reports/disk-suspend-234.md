# Disk suspend in 0.1.234

The desktop F4 menu now writes and loads a single independent
`saves/debug-tools/suspend.ffsuspend`. The recording begins on a native
Game File, field recovery, or Debug Scenario load. The file contains the
native field anchor, debug encounter setup if used, up to 12,000 later
inputs, and an endpoint fingerprint. Capture verifies that the recording
reconstructs the live state. At a stop it reconstructs the completed
prefix, leaving the failed input available to retry manually. Load checks
the game-data and text-layout identities, verifies the endpoint, and
publishes the reconstructed game paused. A failed or cancelled load
leaves the current session in place. The file is written atomically.

An expired recording needs a newer native checkpoint. New Game and legacy
Replay State sessions can start suspend recording by loading a native
Game File or a field recovery. This feature does not change the native
Game File or Replay State formats.

The Windows system-menu test wrote a 95,002-byte suspend in retail
formation 4 after battle initialization. It discarded the in-memory
battle, rejected a file with a damaged endpoint fingerprint, restored the
intact file, and matched the uninterrupted battle after advancing both
runs to the same frame. It also checked cancellation and verified that
loading left the file byte-identical. This exercise used 67 recorded
battle ticks. The active automatic stop log was empty, so no current
organic stop was replayed.

The same test loaded the Android-native File 30 using the Mobile asset
set. It verified the location, leader, gil, saved party order and sprite
images, then rendered the three-row list and the confirmation before
loading the unchanged file. The title frontend, native save contracts,
and historical title checkpoint contracts also passed. All 25 existing
player, Debug, and archived save files in the launcher directory matched
their pre-test hashes.
