# YKit's own words (ykit/i18n.h: the catalog kit_tr_kit). The source language: every message is here.
# A program may give its own for some of them instead (kit_host: reset, elapsed, count).
# After a change: tools/gen-i18n.py

## the kit's parts

# a setting row's button putting the setting back
kit-reset = Reset
# the question before something is deleted (kit_confirm): its buttons, when the caller names none
kit-cancel = Cancel
kit-close = Close
kit-confirm = Confirm
# the time's and the date's fields: their buttons' tips, the headings over the hours and the minutes
kit-time-pick = Pick a time
kit-date-pick = Pick a date
kit-hour = Hour
kit-minute = Minute
# names and values (kit_pairs): the empty fields, a stored value not shown, the buttons, what is wrong with a line
kit-pairs-name = Name
kit-pairs-value = Value
kit-pairs-kept = Unchanged
kit-pairs-add = Add
kit-pairs-remove = Remove
kit-pairs-nameless = A name is missing
kit-pairs-bad = “{ $name }” cannot be a name
kit-pairs-twice = “{ $name }” is there twice
kit-pairs-many = { $n } at most
kit-pairs-again = The name is another: type its value again
# a picture before and after (kit_image_compare): beside each other, or a divider dragged over them
kit-compare-beside = Side by side
kit-compare-divider = Divider
# a duration over a minute (kit_duration_text; under a minute it is "45s")
kit-elapsed = { $m }m { $s }s
# a folding section's counts beside its title (ykit/stack.h)
kit-count-waiting = { $n } waiting
kit-count-review = { $n } to review
kit-count-running = { $n } running
# the built-in themes' names (kit_theme_label)
kit-theme-night = Night
kit-theme-day = Day
# a terminal starting, before its program has written anything (kit_term_look.starting left NULL)
kit-term-starting = Starting…

## CUI's words (kit_tr_cui_strings: cui_strings)

# the calendars
kit-month-1 = January
kit-month-2 = February
kit-month-3 = March
kit-month-4 = April
kit-month-5 = May
kit-month-6 = June
kit-month-7 = July
kit-month-8 = August
kit-month-9 = September
kit-month-10 = October
kit-month-11 = November
kit-month-12 = December
kit-month-short-1 = Jan
kit-month-short-2 = Feb
kit-month-short-3 = Mar
kit-month-short-4 = Apr
kit-month-short-5 = May
kit-month-short-6 = Jun
kit-month-short-7 = Jul
kit-month-short-8 = Aug
kit-month-short-9 = Sep
kit-month-short-10 = Oct
kit-month-short-11 = Nov
kit-month-short-12 = Dec
kit-weekday-1 = Monday
kit-weekday-2 = Tuesday
kit-weekday-3 = Wednesday
kit-weekday-4 = Thursday
kit-weekday-5 = Friday
kit-weekday-6 = Saturday
kit-weekday-7 = Sunday
kit-weekday-short-1 = Mon
kit-weekday-short-2 = Tue
kit-weekday-short-3 = Wed
kit-weekday-short-4 = Thu
kit-weekday-short-5 = Fri
kit-weekday-short-6 = Sat
kit-weekday-short-7 = Sun
kit-weekday-min-1 = Mo
kit-weekday-min-2 = Tu
kit-weekday-min-3 = We
kit-weekday-min-4 = Th
kit-weekday-min-5 = Fr
kit-weekday-min-6 = Sa
kit-weekday-min-7 = Su
kit-today = Today
# a calendar's title: %M the month's name, %Y the year (CUI replaces them)
kit-month-year = %M %Y
kit-prev-month = Previous month
kit-next-month = Next month
kit-prev-year = Previous year
kit-next-year = Next year
kit-prev-years = Earlier years
kit-next-years = Later years
kit-choose-month = Choose a month and year
kit-choose-year = Choose a year
kit-back-to-days = Back to the days
# a Markdown <details> with no <summary>
kit-details = Details
# a Markdown alert's name ("> [!NOTE]")
kit-alert-note = Note
kit-alert-tip = Tip
kit-alert-important = Important
kit-alert-warning = Warning
kit-alert-caution = Caution
# a diff's folded rows; %d is the count (CUI replaces it)
kit-unchanged-line = 1 unchanged line
kit-unchanged-lines = %d unchanged lines
# the file browser
kit-files-back = Back
kit-files-forward = Forward
kit-files-up = Up
kit-files-reload = Reload (F5)
kit-files-filter = Filter
kit-files-name = Name
kit-files-modified = Date modified
kit-files-size = Size
kit-files-unreadable = This folder could not be read
kit-files-no-match = Nothing matches the filter
kit-files-empty = This folder is empty
