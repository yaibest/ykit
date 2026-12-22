# YKit

ycode 和 YRemote 共用的界面部件、外观和布局件（建在 CUI 上；ycode 第 18 批拆出，设计在 ycode 的 `docs/design/libs/libs.md`，gallery 和 i18n 在 `docs/design/libs/ykit-gallery.md`）。这里只放规则；接口说明写在头文件开头的注释，改动写进 `CHANGELOG.md`。

## 规则

- **纯 C99，Apache-2.0。** 平台层只在系统要求时用 Objective-C（`.m`，托盘）。不用 Rust、Go、C++。引进的代码只用宽松许可证（MIT、BSD、zlib、Apache-2.0、公有领域）。
- **依赖**：`ykit` 只依赖 CUI；`ykit_term`（libghostty-vt、ybase）和 `ykit_editor`（ybase 的 ytext、ysyntax、yos）由程序要了才建（`YKIT_GHOSTTY`、`YKIT_EDITOR`）。第三方库不放进这个仓库：在程序里由程序给 target；单独构建时 `cmake/deps.cmake` 用旁边的（ycode 的 `third_party/`）或 `tools/fetch-deps.sh` 照 `deps.lock` 取来的。
- **不认识任何程序。** 程序的文字、快捷键、厂商标志、语法配色、数据都经 host 给（`kit_host`、`kit_term_host`、`kit_editor_host`）；源码里不写程序的名字，不 include 程序的头文件（`tools/check.sh` 查）。
- **名字一律 `kit_` / `KIT_`**，头文件在 `include/ykit/`，程序写 `<ykit/…>`。
- **Winc 只能借鉴 `ad6d8bf`（2026-11-24，Apache-2.0）及之前的版本**，之后是 GPL，不看不抄。翻译来的文件开头写 `/* Translated from Winc (https://github.com/DEEIX-AI/Winc), crates/<路径>, Apache-2.0. */`，并更新 `NOTICE`。

## 界面文字和语言

- **语言归程序。** 有哪些语言、现在用哪种由程序定（`kit_tr_set_locale` 给标签）；YKit 只带它自己部件的词（`src/i18n/locales/<语言>/kit.ftl`），没有的语言退回英文，程序可以补语言包（`kit_tr_add_pack`、生成器的 `--for`）。
- **部件里不写英文字面量**：YKit 的词在 `kit.ftl`（en-US 是源语言），改了就跑 `tools/gen-i18n.py`；程序会说不同的话的，经 host 覆盖。gallery 的词在 `examples/locales/`（`examples/gen.sh`）；假数据（文件名、命令、路径）不算界面文字。
- **布局要扛得住别的语言**：按钮、chip、标签、菜单项的宽度跟文字走，放不下用 `kit_fit_text` 截断；不拼接句子（一句话一条消息，变量写在消息里）；宽度一律量出来，不按字节估。
- **从右往左**：CUI 镜像布局，canvas 里画的是自己的：画之前问 `cui_paint_rtl(ui)`，从另一边画（第一项在右、箭头朝左）；要在下一帧构建时用（命中测试），在 paint 里记进部件的状态。还没镜像的部件列在 gallery 设计的“第 4 步做成的样子”里。

## 约束（从 ycode 继承，评审逐条对照）

- 一切都有上限（缓存、缓冲、列表），常量旁写明到上限时怎么办；没有上限的增长按 bug 处理。
- 热路径（每帧、每行）不 malloc；小分配失败 abort。
- **每个可交互的部件有自己的 id**，同一帧里不重复：部件内部的固定 id（`"sel"`、`"md"`）要放在调用方给的 id 下面（`cui_push_id`），同一个回调画两次要各推一个 id。CUI 只在调试构建的 stderr 说一句，`ctest` 遇到就判失败。
- **纹理属于它的 `cui_ctx`**：跨上下文的缓存要带上下文，用地址判断“是不是同一个”时，新上下文（`kit_look_install`）要忘掉落在同一地址上的旧项。
- 文字按字节截断不能切在字符中间（`kit__snprintf`；截断后还接内容时按字符算长度）。
- 借来的指针不跨过会释放它的地方。
- 浮层、菜单、对话框不超出窗口，放不下的在自己里面滚；长列表只构建看得见的行；开合和切换有动画（ycode CLAUDE.md 的“可视区域与尺寸”和“界面规则”）。

## gallery 和测试

- **新的公开部件，同一个提交里放进 gallery 的某一页**（`examples/`）。`tools/coverage.py` 查：部件头文件里的每个函数都在 gallery 或测试里用到（直接调用、作为回调、或经它的宏），不是部件的列在脚本里并写明原因。
- `tools/check.sh`：依赖、构建（ASan/UBSan）、`ctest`（单元测试、生成器、几张截图、短的 fuzz）、文字表、覆盖、规则、Release 下全部截图、长的 fuzz。推送前跑。
- 截图：`tools/shot-diff.sh base HEAD /tmp/a`，改动后 `capture /tmp/b`、`compare /tmp/a /tmp/b`。**纯重构必须逐字节一致**；改了外观的提交写明哪些页变了。Release 下全部约 35 s；ASan 的调试构建慢很多，只在 `ctest` 里拍 Language 页。两边要同一天拍（日历按系统日期标出今天）。
- fuzz：`ykit_fuzz [帧数] [种子]`（ASan 下）随机操作每一页、每种语言、主题、host、窗口尺寸；报出问题时用 `YKIT_FUZZ_SAY=1` 看是哪一页。
- **改它的流程**：在程序的 `third_party/ykit` 里改、跑 `tools/check.sh`、提交、推到 `main`，再在程序里提交新指针（说明写明 YKit 里改了什么）；接口变了写进 `CHANGELOG.md` 并升 `include/ykit/version.h`。用它的程序（ycode、YRemote）钉同一个提交（ycode 的 `tools/sub.sh`）。ycode 里用 ycode 的 `tools/shot-diff.sh` 看绑定层没变。
