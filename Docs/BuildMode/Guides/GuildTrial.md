# 魔王城卧底 · 第一次守城

日常试玩使用 [Playtest Main](GameFlow01.md)。本页记录旧版 A，回放命令为 `PlaytestMain.bat -Branch FlowA -GuildQA=Story`。从魔王城开始，使用 TideLane 的 3D 俯视场景。直接在编辑器里播放 TideLane 会进入[夜鸦主线](GuildFusion.md)。退出后不保留进度，结算时可以直接从酒馆换个卖法再试。

本轮依据 [GameFlow-A](https://gcnpwzkldqv6.feishu.cn/wiki/VZLNwu6BliJ811k1RUOcabdznZb) 里的[可行性版本](https://gcnpwzkldqv6.feishu.cn/wiki/InPDwPA4MivKFikJgorcT2eFn8c)。只验证同一位骑士如何把第一次守城的记忆带到酒馆，再把你卖的东西带回魔王城。

## 第一次怎么玩

1. **先布防。** 修复第二排第二间，放火焰陷阱，在下面一间放史莱姆。金色虚线标出近路。敲钟前可以慢慢看。
2. **看骑士怎么走。** 常速下，敲钟约 15 秒后，雷克被火烧掉 12 点生命，记住了这个位置。约 8 秒后贪财的阿洛才出现。趁他还在门口的 15 秒，点下路守卫房或按 Q 花 1 金扔金袋。错过也能继续。两人各自走路和攻击。
3. **守王座。** 石像鬼自动挡两击，每次反伤 1 点。魔王会自己迎战。此时按 Q 可以撒石灰，让王座前的勇者打空 10 秒。魔王生命归零就会失败。
4. **走进酒馆。** 牧师救走骑士。走传送门去酒馆，右键点村民，点酒桶接两杯，再点交付。走到柜台后才会扣货收钱。
5. **听客人讲。** 两个勇者可按任意顺序接待，等多久都不会走。选好货再交付。拿到情报后可随时去城里查看布防，回来继续点单。
6. **让他们再来一次。** 雷克仍记得原来的火房。点它可以花 3 金和 1 份灵魂精华，把原地改成毒气房，火房右移一间。敲钟前可以撤销并退回花费。两位客人买好货后，准备好再敲钟。

| 你在酒馆做的事 | 回城后能看到什么 |
| --- | --- |
| 卖真火抗药或糖水 | 真药挡住火焰，假药露馅，雷克照常承受 12 点火焰伤害。两种药都挡不住毒气。 |
| 给法师普通酒或苦苔酒 | 苦苔酒和毒气房各吓掉 1 点胆量。胆量归零时，她从来路逃回村里。逃脱会让威胁增加 10 点，也拿不到她的掉落。 |
| 让火房留在原地或搬走 | 雷克不会凭空得知变化。改建后他先撞上毒气，再在下一间试药。 |

## 想慢一点看

| 操作 | 结果 |
| --- | --- |
| 空格 | 暂停，保留现场。鼠标指向角色或房间可以读说明。再按继续。 |
| F1 或 Tab | 打开手记并暂停，可翻页。关闭后回到打开前的状态。 |
| 攻城时 1 / 2 / 3 | 半速、常速、两倍速。也可点上方速度按钮。 |
| Q | 使用当前可用的金袋或石灰。可直接点画面上的按钮。 |
| WASD 或点击地面 | 在酒馆走动，使用 WASD 可以接管自动移动。 |
| Esc | 取消正在进行的操作或返回。没有操作时打开暂停菜单。 |
| M | 开关提示音。 |

## 本轮范围

开场用场景和短句交代，修复、放陷阱和放守卫逐步出现。两次攻城之间可以自由切换视角。进入酒馆后城堡安全，回城时酒馆的客人会等你。灵魂精华用于改建，装备暂作战利品展示，威胁只记录报信后果。没有长期评级、装备加工、雇员、自由扩建或无限模式。

## 工程与验证

- [Flow A 入口](../../../Source/DevKit/Private/GuildTrial/GuildTrialSubsystem.cpp) 通过 `PlaytestMain.bat -Branch FlowA -GuildQA=Story` 回放，启动器同时传入 `-GuildTrial`。会话数据只存内存。默认使用独立的 `%LOCALAPPDATA%\YogProject\GuildTrial`。主线与 `-Branch Original01` 的玩家目录互相独立。启动脚本仅为这次试玩传入 `-NoDebugExecBindings`，让 F1 打开手记，避免触发引擎的线框视图。
- [规则](../../../Source/DevKit/Private/GuildTrial/GuildRules.h) 持有房间、来客、交易和战斗，按 60 Hz 更新。技能和每个单位各自计时。金币、库存和交付结果只在抵达柜台并完成动作时结算。
- [场景](../../../Source/DevKit/Private/GuildTrial/GuildStage.h) 装配[夜鸦前厅、霜门与角色](FlowArt.md)，沿原有路径取样移动。[交互](../../../Source/DevKit/Private/GuildTrial/GuildPlay.h) 沿用 Harbor 的控制、碰撞与镜头。[界面](../../../Source/DevKit/Private/GuildTrial/GuildView.inl) 共用场景坐标投影和命中区域。

在 Dev01 工作目录运行 [实机回放](../../../Scripts/GuildTrial/Check.py)。每次新建独立测试目录，使用游戏视口输入和 Slate 截图。可用 `--output` 指向空间足够的临时目录。若指定 `--seed`，只提供用于测试的 TideLaneWake.v1，脚本会复制到隔离目录并比对哈希。

```powershell
python -B -X utf8 Scripts/GuildTrial/Check.py
python -B -X utf8 Scripts/GuildTrial/Check.py Story --audio
```

| 回放 | 核对内容 |
| --- | --- |
| Story | 使用 Playtest Main 的 FlowA 回放，首次守城、村民接酒、假药、苦苔酒、改建、逃跑与王座。 |
| Learn | 在 15 帧下等候、慢放、用空格暂停查看人物和房间、按 F1 回看、按 D 接管走位、按 Esc 取消交付、途中往返、撤销改建、翻页和重开。 |
| Fires | 先接待法师，正常卖酒，保留原来的火房。 |
| Honest | 不干预，卖真药，验证王座被攻破。 |
| Retry | 从失败结果重返酒馆，改变选择再守一次。 |

查看测试目录里的 `check.json`、每局 `Game.log` 和 `Saved/GuildQA`。自动回放覆盖操作和结果，玩家是否能自行理解仍需亲自试玩判断。
