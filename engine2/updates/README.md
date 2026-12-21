# Publishing Tideline updates

The desktop game reads [channel-v1.txt](channel-v1.txt) over HTTPS from the public `main` branch. This includes alpha releases. A GitHub draft, a release marked latest, or a tag alone cannot change the offered version. Offline clients can keep playing. The command-line server does not initiate downloads.

## Release checklist

1. Set `version` in `engine2/src/updates.hpp`, the Windows display version, the macOS bundle build number and both download tables. Use a numeric version such as `2.0.0-alpha.10`, `2.0.0-beta.1`, `2.0.0-rc.1` or `2.0.0`. Keep the four package names and the signing public key stable.
2. Build, test and collect the four final packages in one directory. During packaging the checked-in feed still describes the previous build. Run the signed-channel test again after signing.
3. From the repository root use OpenSSL 3 and the original Ed25519 private key. Store the key outside the repository and keep a protected backup. Losing the key requires a manual upgrade for existing clients. Do not sign development fixtures, partial releases or packages from untrusted sources.

```sh
python3 engine2/packaging/sign_update.py "$PACKAGES" --key "$SIGNING_KEY" \
  --note "First change" --note "Second change" --note "Third change"
"$BUILD/tide-update-tests" engine2/updates/channel-v1.txt "$PACKAGES"
(cd "$PACKAGES" && sha256sum -c SHA256SUMS.txt)
```

4. Commit the generated channel together with the tested source. Tag that commit with a leading `v`. Upload the four packages and `SHA256SUMS.txt` to the matching GitHub release. Publish the release before advancing `main` so an update never points to a draft. Never overwrite the files of a published version. Publish a higher version for a correction.
5. Download all four public assets and verify against the signed channel. From installed clients run `tideline --check-updates` or open **Updates → Check now**. GitHub may briefly cache the previous channel. Check a real upgrade from the preceding version on each platform before announcing it.

## Format and verification

Line 1 is a hex Ed25519 signature over the exact subsequent bytes including the final LF. The signed body contains a format identifier, version, three ASCII release-note lines and four filename, byte count and SHA-512 records. The client chooses a fixed package name and constructs the release URL itself. It rechecks package contents before handing off to the installer. The separate SHA-256 list supports manual verification. The client uses the [Monocypher 4.0.3 release](https://monocypher.org/download/) with its optional Ed25519 module under [CC0](../third_party/monocypher/LICENCE.md).

The updater signs release metadata independently of OS signing and notarization. It runs with the current user's permissions. Install in a writable directory. Keep profiles outside the game directory and close other running copies or local servers before upgrading.
