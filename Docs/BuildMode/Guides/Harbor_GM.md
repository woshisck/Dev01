# V1-26 方舟商埠开发工具

这套工具包含游戏内 GM 和使用项目 Lua.dll 的离线回归。两者调用同一套生产、工资、市场、订单和日程接口。离线结果只能证明对应脚本路径。走位、手柄或键鼠、UI 遮挡、真实背包、存档文件权限和候选包仍需在 UE 验证。

## 从游戏开始

> 本页记录方舟开发版的工具，适用于 P4 CL224 的旧试玩。当前的 [原版 01](GameFlow01.md) 和 [合并版](GuildFusion.md) 由各自的启动脚本进入，均不启用这些开发工具。

在方舟旧版的 Development 游戏中按 F9，或从主菜单、手环底部打开开发工具。独立启动可用 `-HarborGM`，同时传入 `-HarborPlayer` 时禁用工具。面板开启期间暂停经营，小游戏期间先完成本轮。Shipping 与 Test 不提供开发入口。

1. 正式局可查账、查看批次、预览信息层级、独立推演和填验收记录。需要干预时，选择“复制当前局到独立测试区”，或输入种子后按“新建 / 重置测试局”。新局默认种子 1717。
2. 确认 HUD 显示“GM 测试局”。按 F9 收起工具，继续在相同街区操作。测试状态不连接玩家真实背包，正式局及其自动档留在原处。测试区使用模型中的物资，可从 GM 发放。
3. 主页可单步 1 分钟、10 分钟、一个市场周期、一天，或推进到收票。遇到强制决策、小游戏或结局会提前停住。收起面板按正常流程处理，也可在“事件与机制”选择决策。
4. 在测试局可写入或读取 `Saved/HarborQA/Test.v1`，睡醒也会尝试写入。测试快照包含种子、配置文本和测试状态，不含调试历史。未收到写入成功的提示时保留上次有效快照。按“返回正式局”会丢弃本次未存测试进度。
5. 在“记录与导出”导出独立的 `Saved/HarborQA/Scene-<GUID>.csv`。清理只清空内存中的调试列表，流水、回执和已写文件仍保留。每次导出创建新文件。

### 常用检查

| 入口 | 操作与判断 |
|---|---|
| 资金与物资 | 把余额整数部分设为 80，数量填 15，使用同一防重请求号连点发放。只记一笔调试发放，余额保持 95。清理日志后再试，仍显示重复拦截。调试发放不计经营收入，也不生成成交样本。 |
| 资金与物资 | 仓库只有 2 个空位时发放 3 件，只入库 2 件。可发临期品、变更商行库存、需求、预算，或按正式报价和交割规则实际采购与售出。 |
| 人员、技能与计划 | 逐个选候选人和工位。签约后可安排订单、变更岗位、搬运和代售授权、技能、关系、加班。快拆、精拆、烟熏、深度净化使用已有工艺。净水机可模拟耗材用尽。 |
| 事件与机制 | 触发海潮两次，检查只有一个生效来源。撤回时只能结束 GM 自己触发的事件。查看阶段、关联人和限制。可切换日程触发、漫游、准入等机制。迁居剧本可申请或关闭资格。 |
| 状态与交易追踪 | 输入业务、事件、合同、订单、任务或批次编号进行部分匹配。可查看容器、可取量、占用、版本、流水顺序和前后余额。托管支付不会再次从钱包扣费。没有匹配记录时检查编号、当前局和日志保留范围。 |
| 状态与交易追踪 | 在“批次与交割”循环选择商品。检查商户预算、库存、原始需求、窗口中位数、速率和逐笔样本排除原因。在“手环权限预览”核对玩家可见字段。 |
| 联合沙盒 | 同一初始条件比较商行快售、自己加工摆摊、雇员加工。可展开逐笔流水。切换市场场景后按“运行市场对照”。可暂停或继续，离开页面取消未完成的批次。完整结果可在记录页导出。 |

## 制作配置

在 Dev01 根目录使用 64 位 Python 3.11 或更高版本。脚本读取 `Binaries/Win64/Lua.dll` 和当前 `Content/Script/Harbor`，无需启动引擎。以下示例使用 PowerShell。

```powershell
$qa = "Scripts/HarborQA/Run.py"
$template = py -3.13 -X utf8 $qa template --version candidate-1
py -3.13 -X utf8 $qa validate $template
```

模板列出当前版本全部可修改的键与值。编辑单独的 UTF-8 文件，在所有行使用同一个新版本号，允许只保留要覆盖的行。备注含半角逗号时用双引号包住。数字不能空白，布尔值写 `true` 或 `false`。不执行输入文件中的任何 Lua 代码。

```csv
version,group,id,field,value,note
fish-2,run,-,seed,1717,对照种子
fish-2,run,-,days,30,天数
fish-2,recipes,kitchen,minutes,8,缩短单份工时
fish-2,candidates,1,wage,26,新签约日薪
fish-2,market,-,period,60,刷新分钟
fish-2,light,-,radius,3,照明半径
fish-2,visitors,-,duration,90,访客停留分钟
fish-2,events,tide,stage,90,海潮阶段分钟
```

| 组 | 键和单位 |
|---|---|
| run | `district` 与 `target` 为当前区域 `slum`。`mode` 可用 `savings` 或 `move`。`seed` 为 32 位无符号整数，`cash` 为开局 CP，`background` 控制漫游。`days` 为 1 至 90，`capacity` 为 20 至 2000 条调试记录。`residents`、`pickers`、`workshops`、`extraShops` 为经济场景规模。 |
| game、day、costs、electricity | 仓库容量、存款目标、时间节点、费用和用电。时点为当日零点后的分钟，价格单位 CP，功率单位 W。 |
| light、visitors | battery 与 oilCapacity 为照明分钟，radius 为覆盖格数。油灯容量须至少容纳一次补油。来访时点 at 为当日零点后的分钟，duration 为停留分钟。先熄灯再改参数，跨当天来访时点或容量小于余量时，返回正式局后应用并新建测试局。 |
| market、goods、samples、privateTrade、stalls | 市场周期、商品价格、初始供需、可信成交阈值、独立商户预算和摊位费用。`slow`、`fast` 是 0 至 1 的系数，`fee` 是百分数。 |
| recipes、minigame、repair | 工位 ID、工时、岗位、耗材、小游戏和维修委托。可覆盖已有 `input.Minnow` 等原料与产出键。 |
| candidates、shift、relocation、events | 候选人按 1 至 5 的模板序号选择。可调班次、迁居费用与资格时长、已注册的区域事件时点及阶段。 |

运行 `py -3.13 -X utf8 $qa validate .\Saved\HarborQA\Profile.csv` 校验。打开 F9 时会读取该路径，进入“配置校验与回滚”查看候选版本，按“采用候选配置”才切换。需要再次读取时先关闭再打开 F9。可回滚一版或恢复正式参数。错误指明文件、行、字段，保留原生效版。新局参数重置后采用。工时变化只应用于新任务，旧工单和已签约日薪保留。已有订单、欠票、事件、迁居申请等与修改冲突时会拒绝，待业务结束再试。配置只在测试调用期间临时覆盖，返回、暂停和异常都会还原。

## 运行和重放

```powershell
$qa = "Scripts/HarborQA/Run.py"
py -3.13 -X utf8 $qa test ReleaseGuard Tools
py -3.13 -X utf8 $qa test Core Crew Trade
$batch = py -3.13 -X utf8 $qa lab --scenario all --days 30 --seed 1717 --build "local-dev"
py -3.13 -X utf8 $qa replay $batch[0] --build "local-dev"
py -3.13 -X utf8 $qa lab --scenario compare --days 14 --profile .\Saved\HarborQA\Profile.csv
```

每批在 `Saved/HarborQA/Runs` 生成新目录。`run.json` 记录构建标签、Lua 源与 DLL 摘要、用时、状态。失败退出码非零。`test` 为每个套件创建独立解释器和日志。`lab` 保存 `Profile.csv`、`daily.csv`、`ledger.csv`。无覆盖时配置文件为空。`replay` 使用原配置、种子、天数和场景重新执行，比较日表和逐笔流水的 SHA256。修改参数后另运行一次 `lab`，按场景和日关联新旧表，不修改原批次。

| 场景 | 执行与读数 |
|---|---|
| `compare` | 运行 `direct`、`cook`、`staff` 和空转 `idle`，均可单独选择。按真实营业时间采购，厨台路线摆摊标价 25，工资与船票照常结算，停电时核对现金与库存。达到目标或失败即停止。无观察备用金。实收、支出、成交量和劳动为累计数，首笔回款与售罄时刻为当日事件相对开局首日零点的分钟。未售库存不折现。 |
| `base`、`shortage`、`hoard`、`outlier`、`expiry`、`expand`、`regional`、`poor`、`combined` | 以净水观察基准、断供、囤积、异常交割、临期、扩产、区域供给差、商户预算不足和联合干预。默认 100 名居民、10 名拾荒者、3 家工坊通过供需参数模拟。联合干预第 10 至 14 日断供，第 20 日起增加工坊。市场组单独拨付不计经营收入的观察备用金。日表记录该日交割量、市场观察窗口的资金变化和窗口结束时的库存、报价、预算。主体规模是模拟群体数量。 |
| `all` | 执行上述全部路线与场景。市场场景复用报价与结算代码，独立参数只描述供需、预算和事件条件。 |

## 验收证据

游戏内“验收记录”按回车保存每一项，填写实际结果、业务编号和证据链接后再选择通过或失败。导出成功后点“复测”会保留上一条记录号，重新填写本次构建与证据。面板只检查链接和必填字段。命令行可校验证据文件存在且非空，写入 SHA256，按用例从设计库读取步骤和预期。更换设计库位置时传 `--cases` 指向 `交付与验收/验收记录.csv`。

```powershell
$qa = "Scripts/HarborQA/Run.py"
$test = py -3.13 -X utf8 $qa test Tools --build "local-dev"
if ($LASTEXITCODE -ne 0) { throw "请保留失败日志并记录实际结果" }
$argsQA = @($qa, "record", "--case", "QA-155", "--environment", "Lua",
    "--build", "local-dev", "--version", "base-1", "--seed", "1717",
    "--initial", "Port GM 独立测试局", "--actual", "缺证据阻止导出，复测保留前号",
    "--business", "GM-local-only", "--result", "通过")
$first = py -3.13 -X utf8 @argsQA --evidence "$($test[0])/Tools.log"
```

再次运行后，使用新日志和 `--retest $first` 生成另一条记录。需要时用 `--defect` 关联缺陷。失败与阻塞也分别保留证据。`record.csv` 不会覆盖设计库原表或玩家存档。

- QA-03、16、29、37、155 可先运行 Tools。ReleaseGuard 校验关闭开发开关后的 Lua 路径、入口与存档隔离。
- QA-01、47 在 UE 做干净安装、走位、设施和小游戏检查。QA-96、154 需要验证真实存档写入失败恢复。QA-45、46、153 核对两种通关条件。
- QA-30、95 需在干净的正式候选包中确认无 GM、无手动存档，分别完成成功和失败再新开局。记录环境使用 `UE-Shipping`。开发包的 UE 截图和日志使用 `UE-Development`，离线用 `Lua`。
