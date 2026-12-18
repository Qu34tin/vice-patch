// Every feature of the DLL. Adding one: its folder under features/, then one line here.
#include "features.h"
#include "features/exit-game/exit_game.h"
#include "features/pad-cursor/pad_cursor.h"
#include "features/skip-start/skip_start.h"
#include "features/update/update_feature.h"

namespace vp {
const Feature kFeatures[] = {
    exit_game::feature,
    pad_cursor::feature,
    skip_start::feature,
    update_feature::feature,
};
const int kFeatureCount = sizeof kFeatures / sizeof kFeatures[0];
}  // namespace vp
