/* Which program this is, for ybase (base/app.h: every program that links it defines YB_APP once): the gallery, built
 * with the terminal and the editor. It writes nothing anywhere: no data folder is used. */
#include "base/app.h"

const yb_app_info YB_APP = { "ykit-gallery", "YKit Gallery", "YKIT_GALLERY_", ".ykit-gallery", "dev.ykit.gallery", "0" };
