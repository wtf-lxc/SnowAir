# SnowAir Ling compatibility fork

Based on https://github.com/xland/Ling at commit 2ae45005b2863b004b4432bfe85d6e63d7ee44ca (MIT, see LICENSE).
This directory contains public upstream include/src/yoga plus SnowAir compatibility changes. It is not the unpublished original SnowAir framework and does not claim binary compatibility with it.

Compatibility work covers type dispatch without RTTI, window activation/capture/middle-button events, input blocking for inline popups, ancestor visibility and scroll hit testing, correct child ownership in scroll containers, tray appearance, text selection/read-only/single-line input/formatting and selectable labels.

Build via Native/CMakeLists.txt. The main application source list is retained from SnowAir.vcxproj; no application feature is excluded to bypass an error. The original SNOWAIR_LITE configuration is retained.
