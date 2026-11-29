/*
 * nv2a_dk_saltynx.h -- SaltyNX overlay writer (Status Monitor Overlay /
 * Horizon OC Monitor): the host writes this title's fps + resolution into
 * SaltyNX's shared page, because SaltyNX's plugins never load into a
 * homebrew title. See nv2a_dk_saltynx.c for the protocol and the proof.
 *
 * One call, from present(), after the image is queued: the writer keeps
 * its own per-second fps count and 10-frame tick ring from the presents
 * it sees, so the corner counter in nv2a_dk.c is untouched.
 */
#pragma once

#include <stdint.h>

void dk_saltynx_present(uint32_t render_w, uint32_t render_h,
                        uint32_t view_w, uint32_t view_h);
