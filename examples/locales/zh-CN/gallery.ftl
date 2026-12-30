# The gallery's own words in Simplified Chinese (en-US/gallery.ftl is the source).

g-language-name = 简体中文

## the frame

g-title = YKit 组件库
g-theme = 主题
g-host = 词来自
g-host-kit = YKit
g-host-own = 组件库自己
g-language = 语言
g-direction-ltr = 从左往右
g-direction-rtl = 从右往左

## the pages

g-page-language = 语言
g-page-look = 外观
g-page-rows = 行
g-page-fields = 输入框
g-page-buttons = 按钮
g-page-controls = 控件
g-page-settings = 设置
g-page-menus = 菜单
g-page-overlays = 浮层
g-page-feedback = 反馈
g-page-charts = 图表

## Language

g-lang-in-use = 当前语言
g-lang-gallery = 组件库的词
g-lang-kit = YKit 的词
g-lang-direction = 方向
g-lang-plurals = 复数
g-files = { $n } 个文件
g-lang-platform = { $platform ->
    [macos] 在 macOS 上：⌘ 是主键
    [windows] 在 Windows 上：Ctrl 是主键
   *[other] 在 Linux 上：Ctrl 是主键
}
g-lang-units = 计数和时长
g-lang-fallback = 回退
g-lang-ykit-words = YKit 自己的词
g-lang-months = 月份（短）

## Look

g-look-palette = 配色
g-look-icons = 线条图标
g-look-fit = 放得下的文字
g-look-fit-note = 路径从中间截断，放进下面的宽度
g-look-baseline = 行里的文字位置

## Rows

g-rows-group = 一组
g-rows-other = 另一组
g-rows-row = 第 { $n } 行
g-rows-states = 行的几种样子
g-row-plain = 平常
g-row-hovered = 悬停
g-row-selected = 选中
g-row-unfocused = 选中，列表没有键盘

## Fields

g-fields-field = 带工具的输入框
g-fields-input = 输入
g-fields-placeholder = 输入点什么
g-fields-framed = 带边框
g-fields-disabled = 不可用
g-fields-password = 密钥
g-fields-area = 多行
g-fields-search = 搜索
g-fields-search-ph = 搜索设置

## Buttons

g-buttons-text = 文字按钮
g-btn-tinted = 着色
g-btn-neutral = 中性
g-btn-ghost = 幽灵
g-btn-primary = 主要
g-btn-danger = 危险
g-btn-disabled = 不可用
g-buttons-tools = 工具按钮
g-buttons-chips = 小按钮
g-chip-agent = 演示 agent
g-chip-model = 一个模型
g-chip-mode = 先问我
g-buttons-small = 小部件
g-link = 一个链接
g-badge = 一个标签
g-tip-copy = 复制
g-tip-add = 添加
g-tip-settings = 设置

## Controls

g-controls-switch = 开关
g-on = 开
g-off = 关
g-controls-stepper = 步进器
g-controls-segmented = 分段
g-seg-day = 日
g-seg-week = 周
g-seg-month = 月
g-seg-year = 年
g-controls-narrow = 分段，窄
g-controls-select = 选择
g-sel-small = 小
g-sel-medium = 中
g-sel-large = 大
g-controls-check = 复选框
g-check-one = 记住这个
g-check-two = 每次都
g-check-three = 先不
g-controls-when = 时间、日期、一周里的几天
g-controls-pairs = 名称和值
g-controls-range = 日期范围
g-range-text = 12月1日 – 12月21日
g-range-week = 最近 7 天
g-range-month = 本月

## Settings

g-settings-title = 通用
g-settings-crumb = 设置
g-settings-section = 外观
g-set-theme = 主题
g-set-theme-desc = 窗口的配色；内置夜和日两种。
g-set-size = 文字大小
g-set-motion = 动画
g-set-motion-desc = 面板开合时有动画。
g-set-empty-section = 钩子
g-set-empty = 还没有设置
g-set-note = 改动立即生效。
g-settings-head = 账号
g-settings-add = 添加
g-set-account = 第一个账号
g-nav-general = 通用
g-nav-look = 外观
g-nav-keys = 快捷键

## Menus

g-menus-dropdown = 下拉菜单
g-menu-open = 打开…
g-menu-save = 保存
g-menu-recent = 最近
g-menu-checked = 自动换行
g-menu-disabled = 现在不行
g-menu-delete = 删除
g-menu-label = 颜色
g-menu-color = 颜色 { $n }
g-menus-field = 选择框
g-menus-long = 很长的菜单
g-menu-long-item = 第 { $n } 项
g-menus-open = 打开
g-menus-context = 在这里点右键

## Overlays

g-ov-dialogs = 对话框
g-ov-long = 长的
g-ov-short = 短的
g-ov-modal = 窗口级的面板
g-ov-popover = 弹层
g-ov-confirm = 删除前问一句
g-ov-confirm-ask = 删除
g-ov-confirm-title = 删除“{ $name }”？
g-ov-confirm-desc = 它的文件会移到废纸篓。回车确认，Esc 取消。
g-ov-confirm-plain = 发送
g-ov-confirm-send = 现在就发送？
g-ov-confirm-times = 确认了 { $n } 次
g-ov-toast = 提示
g-ov-toast-info = 已保存
g-ov-toast-ok = 完成
g-ov-toast-bad = 失败了
g-ov-dialog-title = 移除这个文件夹？
g-ov-dialog-desc = 里面的文件还留在磁盘上。
g-ov-long-title = 长对话框里有什么
g-ov-long-para = 第 { $n } 段：对话框的内容在它自己里面滚动，不超出窗口，按钮一直在下面看得见。
g-ov-cancel = 取消
g-ov-ok = 移除
g-ov-popover-text = 弹层在打开它的东西下面，点别处就关上。
g-ov-modal-title = 固定大小的面板
g-ov-close = 关闭

## Feedback

g-fb-loaders = 加载指示
g-fb-skeleton = 骨架
g-fb-shimmer = 正在处理
g-fb-glow = 运行中
g-fb-alerts = 提醒
g-fb-warning = 一个警告
g-fb-warning-desc = 继续了，但要留意。
g-fb-error = 一个错误
g-fb-error-desc = 没有继续。
g-fb-neutral = 一条说明
g-fb-empty = 这里还没有东西
g-fb-empty-desc = 你添加的会显示在这里。
g-fb-empty-action = 添加一个
g-fb-meter = 用量条

## Charts

g-ch-tiles = 数字
g-ch-tokens = Token
g-ch-time = 时长
g-ch-rate = 命中率
g-ch-up = 多了 12%
g-ch-down = 少了 3%
g-ch-bars = 柱状图
g-ch-rate-label = 90–100%
g-ch-heat = 一年
g-ch-series = 系列配色

## step 4's pages

g-page-data = 数据
g-page-layout = 布局
g-page-workbench = 工作台
g-page-agent = Agent
g-page-stress = 压力

g-data-list = 一组行的卡片
g-data-item-file = 一个文件
g-data-item-folder = 一个文件夹
g-data-item-agent = 一个 agent
g-data-item-term = 一个终端
g-data-json = JSON
g-data-picture = 一张图
g-data-compare = 改动前后的图片
g-data-before = 改动前
g-data-after = 改动后
g-data-none = 仓库里没有
g-data-files = 文件浏览器
g-data-hex = 十六进制
g-data-commits = 提交、分支和合并
g-data-tiles = 方块和 Dock
g-data-avatars = 头像

g-layout-split = 分栏
g-layout-open = 打开侧边
g-layout-close = 关上侧边
g-layout-side = 侧边
g-layout-side-desc = 开合有动画；拖它的边改宽度。
g-layout-rest = 剩下的空间，填满。
g-layout-stack = 一列的区块
g-layout-sec-threads = 会话
g-layout-sec-title = 带标题的区块
g-layout-sec-drag = 拖它的下边改高度；在那里双击恢复原来的高度。
g-layout-sec-files = 文件
g-layout-sec-rest = 占满这一列剩下的部分。

g-wb-tree = 300 行的树
g-wb-tabs = 标签
g-wb-handle = Dock 的把手

g-agent-tools = 工具行
g-agent-read = 读了
g-agent-edit = 改了
g-agent-search = 搜了
g-agent-run = 正在运行
g-agent-fetch = 没取到
g-agent-sub = 子 agent
g-agent-sub-what = 检查测试
g-agent-waiting = 等你
g-agent-waiting-what = 允许一条命令
g-agent-thought = 想了想
g-agent-list = 加进了清单
g-agent-list-what = 测试、文档
g-agent-card = 消息卡片
g-agent-fact-done = 完成
g-agent-card-body = 测试现在都过了。**两处**改动：

    - 遮罩按上下文分开
    - 面包屑从右往左时镜像
g-agent-card-note = 发给了这个会话
g-agent-more = 展开全部
g-agent-less = 收起
g-agent-reply = 回复
g-agent-ask = 请求卡片
g-agent-ask-title = 接下来怎么做？
g-agent-choice1 = 现在就修
g-agent-choice1-desc = 改这两个文件，再跑一次测试。
g-agent-choice2 = 留个说明
g-agent-choice3 = 到这里为止
g-agent-allow = 允许
g-agent-composer = 输入框
g-agent-placeholder = 让 agent 做点什么。@ 提及，/ 命令。
g-agent-role = 角色
g-agent-agent = agent
g-agent-cmd-compact = 把对话压短
g-agent-cmd-review = 检查改动
g-agent-cmd-model = 选模型

g-stress-rows = { $n } 行，长路径
g-stress-long = 没处可断的词
g-stress-sentence = 一句足够长的话，在窄窗口里会折好几行，所以框往下长，绝不超出窗口的边。
g-stress-many = 三十个按钮
g-stress-select = 200 项的选择，在右边缘

## step 5's pages

g-page-terminal = 终端
g-page-editor = 编辑器
g-term-title = 终端：颜色、样式、宽字符
g-term-paste = 粘贴
g-term-select-all = 全选
g-editor-title = 编辑器：一个 C 文件和一个 Markdown 文件并排
g-absent-desc = 这个 YKit 构建里没有 ybase：运行 tools/fetch-deps.sh 再重新配置。

## step 5: the parts the coverage check found missing

g-look-distinct = 区分同名文件的文件夹
g-rows-items = 条目的底色（弹层里的行）
g-ov-tip = 提示：指针停在上面时出现
g-ov-toast-action = 带按钮的提示
g-ov-toast-desc = 文件已移到废纸篓。
g-ov-undo = 撤销
g-ov-cards = 浮动卡片，以及画出来的地方上的提示和悬停卡片
g-fb-painted = 画出来的：加载指示、扫过文字的光、渐隐、图形边上的光
g-layout-maximize = 最大化侧边
g-layout-restore = 还原
g-layout-shown = 可能不出现的区块
g-layout-show = 显示这个区块
g-layout-hide = 隐藏这个区块
g-layout-sec-bots = Bots
g-wb-lifted = 被拖起来的标签（变暗：在这里放开不会去任何地方）
g-agent-kinds = 各种工具的标记
g-agent-reply-actions = 回复的正文和操作
g-agent-translate = 翻译

## the gallery's own words for YKit's

g-host-reset = 回到默认
g-host-elapsed = { $m } 分钟 { $s } 秒
g-host-waiting = { $n } 个在等你
g-host-review = { $n } 个待看
g-host-running = { $n } 个进行中
g-ov-form = 两栏的长表单
g-ov-pick = 从列表里选
g-ov-form-title = 长表单
g-ov-form-name = 名字
g-ov-form-empty = 要有名字。
g-ov-form-text = 它做什么
g-ov-form-text-hint = 占满这一栏剩下的高度。
g-ov-pick-title = 选几个
g-ov-card-kinds = 卡片：嵌在页面里的、浮着的、放行的
g-ov-card-set = 嵌在页面里
g-ov-card-floating = 浮在上面
