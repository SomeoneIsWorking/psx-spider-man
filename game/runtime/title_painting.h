#pragma once

#include "art_scene.h"

#include <optional>

namespace psx::cd {
class Disc;
}

namespace spider {

// The title screen's painting from the disc's CD.WAD, the same file in both titles, for the
// selector's panel. Its 510x239 pixels are not square: the screen shows them 512 to a 4:3 line.
// RE: spider-man-decomp docs/notes/archive.md.
std::optional<psx::present::ArtScene> titlePainting(psx::cd::Disc &disc);

} // namespace spider
