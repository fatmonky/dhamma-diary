fastlane documentation
----

# Installation

Make sure you have the latest version of the Xcode command line tools installed:

```sh
xcode-select --install
```

For _fastlane_ installation instructions, see [Installing _fastlane_](https://docs.fastlane.tools/#installing-fastlane)

# Available Actions

## iOS

### ios release

```sh
[bundle exec] fastlane ios release
```

Build, upload to App Store Connect, and submit for review

### ios upload_only

```sh
[bundle exec] fastlane ios upload_only
```

Only build and upload the IPA (no submission)

### ios listing

```sh
[bundle exec] fastlane ios listing
```

Upload the App Store listing (fastlane/metadata) and screenshots (fastlane/screenshots); no binary, no submission

### ios whats_new

```sh
[bundle exec] fastlane ios whats_new
```

Upload only What's New and the description (fastlane/metadata/en-US) to the app's next version; no binary, no screenshots, no submission

----

This README.md is auto-generated and will be re-generated every time [_fastlane_](https://fastlane.tools) is run.

More information about _fastlane_ can be found on [fastlane.tools](https://fastlane.tools).

The documentation of _fastlane_ can be found on [docs.fastlane.tools](https://docs.fastlane.tools).
