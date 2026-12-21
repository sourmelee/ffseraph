# FFSeraph release builds

Push a `vMAJOR.MINOR.PATCH` tag for a commit already on `main`. That starts
**FFSeraph release** on `main`, as required by the Android signing environment.
The tag must match the versions in `CMakeLists.txt` and the Android manifest.
The workflow builds all packages from the resolved commit, assembles one set of
checksums, and publishes from a draft only after the builds and checks pass.

The downloads cover Windows x64, x86 and ARM64, Linux x86-64 and ARM64,
macOS Apple silicon and Intel, both Android APKs, ROCKNIX R36S, Switch, and
New Nintendo 3DS. Windows, Linux and ROCKNIX also get the files used by the
built-in updater. Switch and New 3DS remain previews. PS4 and Vita development
files have a separate [build and packaging guide](PLAYSTATION_DEVELOPMENT.md).

To rehearse a tag without changing its GitHub release, run:

```sh
gh workflow run release.yml --repo sourmelee/ffseraph --ref main \
  -f tag=v0.2.27 -F publish=false
```

Download the `verified-release` Actions artifact to inspect the assembled set.
Leave off `-F publish=false` to publish a new tag after its checks pass. The
separate **Complete release for Android and Nintendo** workflow remains
available to add those four files to an existing release that lacks them.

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
The signing job uses the signing script from `main` and consumes the unsigned APKs
without running any code from those packages.

## Verify the packages

Desktop jobs run the available native version and contract checks. The final
assembly checks the archive inventory, executable architectures and updater
payloads. Android checks cover archive integrity, alignment, the application
version, ABIs, and the release signature. Switch and New 3DS check the
executable and ZIP structure using pinned devkitPro images. Use an emulator
or device with a private export for title, field, battle and save/load checks.
Record the package SHA-256 and verification level in the release evidence.
Keep player saves, game data and firmware out of the build jobs.

If publication was interrupted, use **Re-run failed jobs** so the publish job
receives the original signed artifacts. The job resumes a partial draft when
its existing files match the verified artifact. Use a new tag to publish
different bytes once a release is public.
