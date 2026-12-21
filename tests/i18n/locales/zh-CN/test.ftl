t-plain = 你好
t-var = 你好，{ $name }
t-two = { $b } 和 { $a }
t-files = { $n } 个文件
t-zero = { $n ->
    [0] 没有
   *[other] { $n } 项
}
t-key = { $platform ->
    [macos] Command
   *[other] Ctrl
}
t-word = { $kind ->
    [cat] 一只猫
   *[other] 别的
}
t-nested = { $a ->
    [x] x 和 { $n }
   *[other] 不是 x
}
t-literal = 括号 { "{" }这里{ "}" }
t-multi =
    第一行
    第二行
t-format = %d 行未改动
