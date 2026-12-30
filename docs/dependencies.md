# Dependencies

The submodules of this repository. The rules for them are the
[template's](https://dirkjink.github.io/cmake-canonical/spec/dependencies/).

| Path | Version | Commit | License | Upstream | Linked by |
| --- | --- | --- | --- | --- | --- |
| external/NewGUI | 0.1.0, untagged (main of 2026-12-28) | 581ddb9150f409d61baeff5e50149c7419e2c999 | MIT | https://github.com/dirkjink/NewGUI.git | liblookcommon (PUBLIC, for tests only), libyarulook, libadwaitalook, libbreezelook, libmintlook, libelementarylook, libcosmiclook, libgreybirdlook, libdeepinlook, libukuilook, libmentalook, libenlightenmentlook, libarclook, libmaterialook, libnumixlook, libambiancelook, libclearlookslook, liboxygenlook, libmotiflook, libnextsteplook, libathenalook, libfvwmlook, libctwmlook, libwindowsclassiclook, libos2warplook, libopenlooklook, libriscoslook, libworkbenchlook, libgemlook, libmetallook, libfusionlook, libplastiklook, libkeramiklook, libplan9look, libbluecurvelook, libserenityoslook, libnimbuslook, libindustriallook, libxfcelook, libraleighlook, libqtcurvelook, libkde2look, libhumanlook, libcruxlook, libkde1look, libmistlook, libthinicelook, libicewmlook, libwindowmakerlook, libfluxboxlook, libenlightenment16look, libaftersteplook, libsawfishlook, libopenboxlook, liboroboruslook, libwaimealook, libescolook, liboceandreamlook, libaginggorillalook, libsmokeylook, libgrandcanyonlook, libgliderlook, libsyllablelook (library PUBLIC, plugin PRIVATE) |

NewGUI deviates from
[DEP-15](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-15):
the look needs an interface version (29) that no release tag has yet. The pin
moves to a tag with the first release that has it.

*Commit* is the full SHA that `git submodule status` shows. *Linked by* names
the packages that link the dependency.

The ports from vcpkg are in `vcpkg.json`.
