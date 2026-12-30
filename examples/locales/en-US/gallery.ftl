# The gallery's own words (examples/: the catalog kit_tr_gallery). The source language.
# After a change: examples/gen.sh (the catalog, and the pack it gives YKit: examples/kitpack)

# each language's name in itself (the language menu shows each in its own)
g-language-name = English

## the frame

g-title = YKit Gallery
g-theme = Theme
g-host = Words from
g-host-kit = YKit
g-host-own = The gallery
g-language = Language
g-direction-ltr = Left to right
g-direction-rtl = Right to left

## the pages

g-page-language = Language
g-page-look = Look
g-page-rows = Rows
g-page-fields = Fields
g-page-buttons = Buttons
g-page-controls = Controls
g-page-settings = Settings
g-page-menus = Menus
g-page-overlays = Overlays
g-page-feedback = Feedback
g-page-charts = Charts

## Language

g-lang-in-use = The language in use
g-lang-gallery = The gallery's words
g-lang-kit = YKit's words
g-lang-direction = Direction
g-lang-plurals = Plurals
g-files = { $n ->
    [one] one file
   *[other] { $n } files
}
g-lang-platform = { $platform ->
    [macos] On macOS: ⌘ is the main key
    [windows] On Windows: Ctrl is the main key
   *[other] On Linux: Ctrl is the main key
}
g-lang-units = Counts and times
g-lang-fallback = Falling back
g-only-english = This sentence is only in English: a language without it shows it so.
g-lang-ykit-words = YKit's own words
g-lang-months = The months, short

## Look

g-look-palette = The palette
g-look-icons = Line icons
g-look-fit = Text that fits
g-look-fit-note = A path cut in the middle to fit the width under it
g-look-baseline = Text placed in a row

## Rows

g-rows-group = A group
g-rows-other = Another group
g-rows-row = Row { $n }
g-rows-states = A row's looks
g-row-plain = Plain
g-row-hovered = Hovered
g-row-selected = Selected
g-row-unfocused = Selected, the list without the keys

## Fields

g-fields-field = A field with tools in it
g-fields-input = Inputs
g-fields-placeholder = Type something
g-fields-framed = Framed
g-fields-disabled = Disabled
g-fields-password = A key
g-fields-area = Several lines
g-fields-search = Search
g-fields-search-ph = Search the settings

## Buttons

g-buttons-text = Text buttons
g-btn-tinted = Tinted
g-btn-neutral = Neutral
g-btn-ghost = Ghost
g-btn-primary = Primary
g-btn-danger = Danger
g-btn-disabled = Disabled
g-buttons-tools = Tool buttons
g-buttons-chips = Chips
g-chip-agent = Demo agent
g-chip-model = A model
g-chip-mode = Ask first
g-buttons-small = Small parts
g-link = A link
g-badge = A badge
g-tip-copy = Copy
g-tip-add = Add
g-tip-settings = Settings

## Controls

g-controls-switch = Switches
g-on = On
g-off = Off
g-controls-stepper = A stepper
g-controls-segmented = Segmented
g-seg-day = Day
g-seg-week = Week
g-seg-month = Month
g-seg-year = Year
g-controls-narrow = Segmented, narrow
g-controls-select = A select
g-sel-small = Small
g-sel-medium = Medium
g-sel-large = Large
g-controls-check = Check boxes
g-check-one = Remember this
g-check-two = Every time
g-check-three = Not now
g-controls-when = A time, a date, the days of a week
g-controls-pairs = Names and values
g-controls-range = A date range
g-range-text = 1 Dec – 21 Dec
g-range-week = The last 7 days
g-range-month = This month

## Settings

g-settings-title = General
g-settings-crumb = Settings
g-settings-section = Appearance
g-set-theme = Theme
g-set-theme-desc = The window's colors; Night and Day are built in.
g-set-size = Text size
g-set-motion = Animations
g-set-motion-desc = Panels open and close with motion.
g-set-empty-section = Hooks
g-set-empty = Nothing set yet
g-set-note = Changes take effect at once.
g-settings-head = Accounts
g-settings-add = Add
g-set-account = The first account
g-nav-general = General
g-nav-look = Appearance
g-nav-keys = Shortcuts

## Menus

g-menus-dropdown = A dropdown
g-menu-open = Open…
g-menu-save = Save
g-menu-recent = Recent
g-menu-checked = Word wrap
g-menu-disabled = Not now
g-menu-delete = Delete
g-menu-label = Colors
g-menu-color = Color { $n }
g-menus-field = A select field
g-menus-long = A long menu
g-menu-long-item = Item { $n }
g-menus-open = Open
g-menus-context = Right click here

## Overlays

g-ov-dialogs = Dialogs
g-ov-long = A long one
g-ov-short = A short one
g-ov-modal = A window-level panel
g-ov-popover = A popover
g-ov-confirm = A question before deleting
g-ov-confirm-ask = Delete
g-ov-confirm-title = Delete { $name }?
g-ov-confirm-desc = Its files go to the trash. Enter answers, Escape does not.
g-ov-confirm-plain = Send
g-ov-confirm-send = Send it now?
g-ov-confirm-times = Answered { $n } times
g-ov-toast = Toasts
g-ov-toast-info = Saved
g-ov-toast-ok = Done
g-ov-toast-bad = It failed
g-ov-dialog-title = Remove this folder?
g-ov-dialog-desc = Its files stay on the disk.
g-ov-long-title = What is in a long dialog
g-ov-long-para = Paragraph { $n }: a dialog's content scrolls inside it, never past the window, and its buttons stay in sight under it.
g-ov-cancel = Cancel
g-ov-ok = Remove
g-ov-popover-text = A popover sits under what opened it and closes on a click elsewhere.
g-ov-modal-title = A panel of a fixed size
g-ov-close = Close

## Feedback

g-fb-loaders = Loaders
g-fb-skeleton = Skeletons
g-fb-shimmer = Working on it
g-fb-glow = Running
g-fb-alerts = Alerts
g-fb-warning = A warning
g-fb-warning-desc = It goes on, but look.
g-fb-error = An error
g-fb-error-desc = It did not go on.
g-fb-neutral = A note
g-fb-empty = Nothing here yet
g-fb-empty-desc = What you add shows here.
g-fb-empty-action = Add one
g-fb-meter = A meter

## Charts

g-ch-tiles = Figures
g-ch-tokens = Tokens
g-ch-time = Time
g-ch-rate = Hit rate
g-ch-up = 12 % more
g-ch-down = 3 % less
g-ch-bars = Bars
g-ch-rate-label = 90–100%
g-ch-heat = A year
g-ch-series = Series colors

## step 4's pages

g-page-data = Data
g-page-layout = Layout
g-page-workbench = Workbench
g-page-agent = Agent
g-page-stress = Stress

g-data-list = A card of rows
g-data-item-file = A file
g-data-item-folder = A folder
g-data-item-agent = An agent
g-data-item-term = A terminal
g-data-json = JSON
g-data-picture = A picture
g-data-compare = A picture before and after
g-data-before = Before
g-data-after = After
g-data-none = Not in the repository
g-data-files = The file browser
g-data-hex = Bytes in hex
g-data-commits = Commits, branches and merges
g-data-tiles = Tiles and the Dock
g-data-avatars = Avatars

g-layout-split = A split
g-layout-open = Open the side
g-layout-close = Close the side
g-layout-side = The side
g-layout-side-desc = Opens and closes with motion; drag its edge.
g-layout-rest = The rest of the space, filled.
g-layout-stack = A column's sections
g-layout-sec-threads = Threads
g-layout-sec-title = A titled section
g-layout-sec-drag = Its height is dragged by its foot; two clicks there give it back.
g-layout-sec-files = Files
g-layout-sec-rest = It takes the rest of the column.

g-wb-tree = A tree of 300 rows
g-wb-tabs = Tabs
g-wb-handle = The Dock's handle

g-agent-tools = Tool rows
g-agent-read = Read
g-agent-edit = Edited
g-agent-search = Searched for
g-agent-run = Running
g-agent-fetch = Could not fetch
g-agent-sub = A sub-agent
g-agent-sub-what = checks the tests
g-agent-waiting = Waiting for you
g-agent-waiting-what = to allow a command
g-agent-thought = Thought
g-agent-list = Put on the list
g-agent-list-what = the tests, the docs
g-agent-card = A message card
g-agent-fact-done = Done
g-agent-card-body = The tests pass now. **Two** changes:

    - the masks are each context's
    - the breadcrumb mirrors right to left
g-agent-card-note = Sent to this thread
g-agent-more = Show all
g-agent-less = Show less
g-agent-reply = Reply
g-agent-ask = A request card
g-agent-ask-title = How should it go on?
g-agent-choice1 = Fix it now
g-agent-choice1-desc = Edits the two files and runs the tests again.
g-agent-choice2 = Leave a note
g-agent-choice3 = Stop here
g-agent-allow = Allow
g-agent-composer = The composer
g-agent-placeholder = Ask the agent to do something. @ mentions, / commands.
g-agent-role = role
g-agent-agent = agent
g-agent-cmd-compact = Make the conversation shorter
g-agent-cmd-review = Review the changes
g-agent-cmd-model = Choose the model

g-stress-rows = { $n } rows, long paths
g-stress-long = Words with no place to break
g-stress-sentence = A sentence long enough to wrap several times in a narrow window, so the box grows down and never out past the window's edge.
g-stress-many = Thirty buttons
g-stress-select = A select of 200, at the right edge

## step 5's pages

g-page-terminal = Terminal
g-page-editor = Editor
g-term-title = A terminal: colors, styles, wide characters
g-term-paste = Paste
g-term-select-all = Select all
g-editor-title = The editor: a C file and a Markdown one, side by side
g-absent-desc = This build of YKit has no ybase: run tools/fetch-deps.sh and configure again.

## step 5: the parts the coverage check found missing

g-look-distinct = Folders that tell same-named files apart
g-rows-items = An item's bands (a popup's rows)
g-ov-tip = A tooltip: shown while the pointer rests on it
g-ov-toast-action = A toast with a button
g-ov-toast-desc = The file was moved to the trash.
g-ov-undo = Undo
g-ov-cards = A floating card, a tooltip and a hover card on painted places
g-fb-painted = Painted: a loader, a sweep over text, a fade, the glow round a shape
g-layout-maximize = Maximize the side
g-layout-restore = Restore
g-layout-shown = A section that can be absent
g-layout-show = Show the section
g-layout-hide = Hide the section
g-layout-sec-bots = Bots
g-wb-lifted = A tab lifted to be dragged (and dimmed: let go here, it goes nowhere)
g-agent-kinds = The tool kinds' marks
g-agent-reply-actions = A reply's body and its actions
g-agent-translate = Translate

## the gallery's own words for YKit's (kit_host: shown with "Words from: The gallery")

g-host-reset = Back to default
g-host-elapsed = { $m } min { $s } s
g-host-waiting = { $n } want you
g-host-review = { $n } to look at
g-host-running = { $n } going
g-ov-form = A form in two columns
g-ov-pick = A list to pick from
g-ov-form-title = A long form
g-ov-form-name = Name
g-ov-form-empty = A name is needed.
g-ov-form-text = What it does
g-ov-form-text-hint = It takes what the column leaves free.
g-ov-pick-title = Pick some of these
g-ov-card-kinds = Cards: set in the page, floating, of rows
g-ov-card-set = Set in the page
g-ov-card-floating = Floating over it
