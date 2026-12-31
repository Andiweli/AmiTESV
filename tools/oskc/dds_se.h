// Pictures of Skyrim Special Edition turned into what the 2011 game has: BC7 into BC1 or BC3 (which the Vita's graphics chip reads),
// and the size down to the 2011 picture's, because memory and frame rate were settled with those. BsaArchive::extract does it.
#pragma once

#include <osk/types.h>

#include <string>
#include <vector>

namespace oska {

// Is there something to do for this file? `se_archive`: it lies in an archive of the Special Edition.
bool dds_is_se(const u8 *data, size_t size, bool se_archive);
// `path` as in the archive ("textures/..."). False with `err` when the file is damaged; `out` is then unchanged.
bool dds_from_se(const std::string &path, const std::vector<u8> &in, std::vector<u8> &out, std::string &err);

// One BC7 block (16 bytes) -> 16 RGBA pixels, row by row. A block of no valid mode is transparent black, as the format has it.
void bc7_decode_block(const u8 *block, u8 out[16][4]);

}  // namespace oska
