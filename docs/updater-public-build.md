# Public updater release candidate

The default Makefile.ctr build is public build 30112 (CIA version 3.0.3).
It ignores updater-test.txt. No PC LAN server is required in a public build.
The LAN diagnostic code is still available with UPDATE_LAN_TEST=1, for internal tests only.
The CIA title ID and graphics/menu art are unchanged.

## Build prerequisites

Install 3ds-curl and 3ds-mbedtls from devkitPro. Retrieve the official Mozilla CA extract from https://curl.se/ca/cacert.pem using a trusted HTTPS connection, and save it as os/ctr/updater-ca.pem before building. Keep this file and its included attribution with the release source. The Makefile embeds it in the CIA/3DSX ROMFS. TLS certificate and hostname verification are mandatory; never disable them to fix a connection error.

## Behavior and limitations

Public HTTPS checks are initiated by CHECK FOR UPDATES in the Updates menu. The 3DS curl port's synchronous DNS means an automatic startup DNS lookup may stall the main menu; this release candidate deliberately does not initiate public network I/O at startup or shutdown. A previously detected newer build is cached and the Vault Boy main menu notice persists across launches. A successful check of an up-to-date build clears the notice. An unsuccessful check does not clear a cached newer-build notice. The local diagnostic startup behavior is unchanged. The user must exit via the game EXIT button before installing a staged CIA via FBI or replacing the 3DSX. No automatic title installation.

## Publishing and testing

Clean build when changing UPDATE_BUILD, UPDATE_LAN_TEST, or APP_VERSION_MICRO. To test a full public update, build a public probe with UPDATE_BUILD=30111 APP_VERSION_MICRO=2 and keep it separate from the release build. Generate the manifest only from the final 30112 binaries, not the probe. Publish both release assets using the exact names fallout2-ce.cia and fallout2-ce.3dsx under v3.0-beta1.1; only then commit docs/update-manifest.txt to the mod-support branch. Test a manual check on probe 30111, CIA download and verification, normal game EXIT, FBI installation, build 30112, cleared notice, offline exit, and save/mod persistence before announcing the release. Test the 3DSX separately. Do not publish the probe or any LAN build. If the feed does not yet exist, GitHub returns HTTP 404; this is not a newer build.

Generate the manifest and SHA256SUMS from the final copied release assets using tools/make-public-update-manifest.py. Host tests: tests/o3ds_host/run-update-https-linux.sh (requires Linux libcurl, OpenSSL and Python). Host tests do not establish 3DS hardware compatibility.
