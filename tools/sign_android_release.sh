#!/usr/bin/env bash
# Sign the checked APK artifacts. Run only from the protected Android job.
set -euo pipefail

: "${TAG:?}" "${KEYSTORE_B64:?}" "${KEYSTORE_PASS:?}" "${KEY_ALIAS:?}" "${EXPECTED_CERT:?}"
[[ "$EXPECTED_CERT" =~ ^[[:xdigit:]]{64}$ ]]
"$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" 'build-tools;34.0.0'
sdk="$ANDROID_HOME/build-tools/34.0.0"
umask 077
keyfile=$(mktemp "$RUNNER_TEMP/ffseraph-key.XXXXXXXX")
trap 'rm -f -- "$keyfile"' EXIT
printf '%s' "$KEYSTORE_B64" | base64 --decode > "$keyfile"
unset KEYSTORE_B64
mkdir -p signed
for package in arm intel; do
    output="signed/FFSeraph-$TAG-Android-$package.apk"
    "$sdk/apksigner" sign --ks "$keyfile" --ks-pass env:KEYSTORE_PASS \
        --ks-key-alias "$KEY_ALIAS" --out "$output" "unsigned/unsigned-$package/aligned.apk"
    digest=$("$sdk/apksigner" verify --print-certs "$output" | sed -n 's/^Signer #1 certificate SHA-256 digest: //p')
    test "${digest,,}" = "${EXPECTED_CERT,,}"
done
