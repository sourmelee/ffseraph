# Android and Nintendo release builds

Run **Complete release for Android and Nintendo** from the default branch and enter
an existing release tag. The workflow adds two Android APKs and two Nintendo preview
ZIPs, a separate `SHA256SUMS-Android-Nintendo.txt`, and a note linking the packages
to the release. The Windows, Linux, macOS and ROCKNIX packages use their existing
workflows. Later release workflows can call `release-android-nintendo.yml` after
creating the target release.
The calling job must grant `contents: write` for the publish job.

## Set up Android signing

Create a GitHub Actions environment named `android-release`. Restrict it to the
trusted release workflow branch and enable reviewer approval where available.
Set these values in that environment:

| Kind | Name | Value |
| --- | --- | --- |
| Secret | `ANDROID_RELEASE_KEYSTORE_BASE64` | Base64 encoding of the existing release keystore |
| Secret | `ANDROID_RELEASE_KEYSTORE_PASSWORD` | Password for the existing key store and key |
| Variable | `ANDROID_RELEASE_KEY_ALIAS` | Alias of the release key |
| Variable | `ANDROID_RELEASE_CERT_SHA256` | SHA-256 digest of the certificate from a previously published APK |

Use the established key to preserve in-place Android updates. Obtain the public
certificate digest with `apksigner verify --print-certs FFSeraph-v0.2.26-Android-arm.apk`.
The signer compares the resulting APKs against this digest before publication.
The signing job only consumes the unsigned APK artifacts and does not check out
or execute code from the release tag.

## Verify the packages

The workflow builds all four packages from the resolved tag commit. Android
checks cover archive integrity, alignment, the application version, ABIs, and the
release signature. Switch and New 3DS check the executable and ZIP structure
using pinned devkitPro images. Use an emulator or device with a private export
for title, field, battle and save/load checks. Record the package SHA-256 and
verification level in the release evidence. Avoid uploading player saves,
game data, firmware or keys to the build jobs.

If publication was interrupted, use **Re-run failed jobs** so the publish job
receives the original signed artifacts. It accepts a previously uploaded file
only when its digest matches. A full rebuild can produce different archive
bytes and should use a new version if the old package is already published.
