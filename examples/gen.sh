#!/bin/sh
# The gallery's catalog (kit_tr_gallery, with the pseudo languages) and its pack for YKit (kit_tr_pack_gallery), from
# examples/locales and examples/kitpack. --check: fail when they are not what the .ftl files make.
cd "$(dirname "$0")/.." || exit 1
python3 -I tools/gen-i18n.py --src examples/locales --ids examples/gallery_tr_ids.h --table examples/gallery_tr_table.c \
    --name gallery --prefix GT_ --drop g- --also src/i18n/locales --pseudo "$@" || exit 1
python3 -I tools/gen-i18n.py --for src/i18n/locales --src examples/kitpack --table examples/gallery_pack.c --name gallery "$@"
