# YKit changes

0.x: a minor version may change the interface; every such change is listed here.

## 0.2.1 (2026-12-20)

- No `yc_` name left inside: the kit calls its own `kit__snprintf` directly.

## 0.2.0 (2026-12-20)

- Renamed: the repository `cui-kit` is `ykit` (GitHub redirects the old URL), the CMake target `cuikit` is `ykit`,
  the headers are under `ykit/` (was `cuikit/`).
- Every public name is `kit_` / `KIT_`: the `yc_*`, `ui_*`, `YC_*` and `UI_*` names are now `kit_*` / `KIT_*` with
  these exceptions, to avoid two names meeting: `ui_section*` → `kit_stack_section*`, `yc_badge` → `kit_badge_colors`,
  `yc_over` → `kit_argb_over` (`ui_over` → `kit_over`), `ui_stroke` → `kit_stroke_draw` (the type `yc_stroke` →
  `kit_stroke`).
- `ykit/version.h`: `YKIT_VERSION_MAJOR/MINOR/PATCH`.

## 0.1.0 (2026-12-19)

- The components, looks and layout parts taken out of ycode; the tray (`tray.h`).
