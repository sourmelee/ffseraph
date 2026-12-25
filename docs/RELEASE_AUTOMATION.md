# FFSeraph release builds

Push a `vMAJOR.MINOR.PATCH` tag for a commit already on `main`. That starts
**FFSeraph release** on `main`, as required by the Android signing environment.
The tag must match the versions in `CMakeLists.txt` and the Android manifest.
The workflow builds all packages from the resolved commit, assembles one set of
checksums, and publishes from a draft only after the builds and checks pass.
The workflow itself comes from `main`, so nothing in it may depend on a
newer source than the tag: the FFOracle version for the launcher is read from
`launcher/recipe-source.json` of the tagged commit.

The downloads cover Windows x64, x86 and ARM64, Linux x86-64 and ARM64,
macOS Apple silicon and Intel, FreeBSD x86-64, ARM64 and x86, both Android
APKs, ROCKNIX R36S, Switch, New Nintendo 3DS, Wii U, PS3, PS4 and PS Vita.
Windows, Linux, FreeBSD and ROCKNIX also get the files used by the built-in
updater. Switch, New 3DS, Wii U, PS3, PS4 and PS Vita remain previews.

Xbox 360 is a **test build**: the release run builds it too and keeps the ZIP
as the artifact `test-Xbox-360`, but it is not published and cannot stop a
release, because it has not run on a console yet. When it has: delete
`test_build` from its row in `release-playstation.yml`, and add
`Xbox-360-preview.zip` with a check for `XEX2` to `tools/assemble_release.py`
and Xbox 360 to the notes in `release.yml`.

To rehearse a tag without changing its GitHub release, run:

```sh
gh workflow run release.yml --repo sourmelee/ffseraph --ref main \
  -f tag=v0.3.9 -F publish=false
```

Download the `verified-release` Actions artifact to inspect the assembled set.
Leave off `-F publish=false` to publish a new tag after its checks pass. The
separate **Complete release for Android and Nintendo** workflow remains
available to add those five files to an existing release that lacks them.

## Build only PS3, PS4, PS Vita and Xbox 360

**PlayStation and Xbox packages** (`release-playstation.yml`) is the part of the
release that builds the PKGs, the VPK and the Xbox 360 folder. Run it by hand to test a branch,
tag or commit. It keeps the ZIPs as Actions artifacts and publishes nothing:

```sh
gh workflow run release-playstation.yml --repo sourmelee/ffseraph --ref main -f ref=main
```

The job downloads PSL1GHT, OpenOrbis, VitaSDK or xsdk with
`tools/fetch_console_sdk.sh`, which pins every file by SHA-256 or commit. It
then runs the target's build script, such as `build-ps3.sh`. To update an SDK, change its address and digest in that
script. The jobs use no secrets and no Sony or Microsoft software. PSL1GHT's own tools sign the
PS3 package the way they sign all PS3 homebrew.
[PlayStation guide](PLAYSTATION.md)

**FreeBSD packages** (`release-freebsd.yml`) builds the FreeBSD part and, when
run by hand, also runs it on FreeBSD systems. [FreeBSD guide](FREEBSD.md)

To test Android, Switch, New 3DS and Wii U builds before tagging, run **Complete
release for Android and Nintendo** with `build_only`. The tag gives the
expected version and does not need to exist yet:

```sh
gh workflow run release-android-nintendo.yml --repo sourmelee/ffseraph --ref main \
  -f tag=v0.3.9 -F build_only=true
```

## Console symbols

Both console workflows keep each console program with its symbols as an
Actions artifact for 90 days: `symbols-New-3DS`, `symbols-Switch` and
`symbols-Wii-U`
(`FFSeraph-vX.Y.Z-TARGET.elf`) from **Complete release for Android and
Nintendo**, and `symbols-PS3`, `symbols-PS4`, `symbols-PSVita` and `symbols-Xbox-360` from **PlayStation and Xbox
packages**. They are not release downloads. To read a crash report from
`ffseraph.log`, match its `pc`, `lr` and stack addresses with the same
version's file:

```sh
arm-none-eabi-addr2line -f -C -e FFSeraph-v0.3.9-New-3DS.elf 0x28a0a0
```

Switch and PS4 reports give offsets from the program's base; pass those to
`aarch64-none-elf-addr2line`, or for the PS4 to `llvm-addr2line` (the PS4
program is linked at address 0, so an offset is its address). For a Wii U
report add `0x2000000` to an offset and use `powerpc-eabi-addr2line`. A New
3DS report needs no base. These files are
built from the same sources as the release, so a re-run of the workflow at the
tag gives the same addresses.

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
version, ABIs, and the release signature. Switch, New 3DS and Wii U check the
executable and ZIP structure using pinned devkitPro images. The PS4 build
validates the PKG with OpenOrbis's package tool, and the final assembly checks
the PKG content ID and the executable inside the VPK. Use an emulator
or device with a private export for title, field, battle and save/load checks.
Record the package SHA-256 and verification level in the release evidence.
Keep player saves, game data and firmware out of the build jobs.

GitHub can take a few seconds to list a new draft and its files. The publish
job waits up to two minutes for each before it stops.

When GitHub has no machine free for a job within 15 minutes, it cancels the
job and the release fails. `release-retry.yml` starts such jobs again, up to
three times. A job that ran and failed is not retried.

If publication was interrupted, use **Re-run failed jobs** so the publish job
receives the original signed artifacts. The job resumes a partial draft when
its existing files match the verified artifact. Use a new tag to publish
different bytes once a release is public.
