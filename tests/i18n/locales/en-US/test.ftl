# test_i18n.c's catalog (kit_tr_test): generated with
#   tools/gen-i18n.py --src tests/i18n/locales --ids tests/i18n/test_tr_ids.h --table tests/i18n/test_tr_table.c \
#       --name test --prefix T_ --drop t- --also src/i18n/locales --pseudo
# and its pack for YKit (tests/i18n/pack):
#   tools/gen-i18n.py --for src/i18n/locales --src tests/i18n/pack --table tests/i18n/test_pack.c --name test
t-plain = Hello
t-var = Hello, { $name }
t-two = { $a } and { $b }
t-files = { $n ->
    [one] one file
   *[other] { $n } files
}
t-zero = { $n ->
    [0] nothing
   *[other] { $n } items
}
t-key = { $platform ->
    [macos] Command
    [windows] Control (Windows)
   *[other] Control
}
t-word = { $kind ->
    [cat] a cat
   *[other] something else
}
t-nested = { $a ->
    [x] { $n ->
        [one] x and one
       *[other] x and { $n }
    }
   *[other] not x
}
t-literal = braces { "{" }here{ "}" }
t-multi =
    first line
    second line
t-only-en = Only English
t-format = %d unchanged lines
