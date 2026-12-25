// 40 Winks is one resident segment (ROM 0x1000, 0x80000400): no overlays to
// load after boot, only the table the runtime looks indirect calls up in.
#include <iterator>
#include "recomp.h"
#include "funcs.h"
#include "librecomp/overlays.hpp"
#include "recomp_overlays.inl"

void winks_register_overlays() {
    recomp::overlays::register_overlays({section_table, num_sections, num_sections},
                                        {overlay_sections_by_index, std::size(overlay_sections_by_index)});
}
