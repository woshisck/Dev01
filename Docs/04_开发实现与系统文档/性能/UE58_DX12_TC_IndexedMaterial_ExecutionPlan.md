# UE58 DX12 通用 MI 参数索引合批开发方案

更新时间：2026-10-16

项目采用 DX12 与普通 Mesh，在引擎材质参数层支持通用 MI 的索引访问。美术继续使用现有材质图、材质实例和通过标准材质输入调用的 .ush；引擎自动生成参数访问代码，并根据对象、实例与材质槽选择原 MI 的参数缓冲区。不要求替换成专用共享母材，也不要求人工整理统一参数字段。

TextureCollection 继续承担按 Index 选择独立贴图的制作需求，保留源尺寸与压缩格式。通用 MI 合批机制同时面向普通 TextureParameter 和 TC 参数；TC 是可选资源组织方式，不能成为使用这套机制的前提。

目标是减少当前游戏视角下的渲染提交成本，同时保持外观、遮挡剔除和纹理流送质量。Draw Call、RenderThread 时间、GPU 时间和显存需要一起验收。不同几何、不同 Shader 或不同渲染状态仍有各自的绘制边界。

## 已确定的制作与技术方向

| 项目 | 执行约定 |
| --- | --- |
| 主平台 | DX12，SM6.6，Resource Binding Tier 3，普通 Surface 材质启用 Bindless。 |
| 几何路线 | 首先验证普通 StaticMesh 重复模型的动态实例化；ISM/HISM 和其他 VertexFactory 分别接入。区域代理是独立的几何优化。 |
| 贴图路线 | 普通 TextureParameter 与 TextureCollection 都由材质参数访问层处理；TC 成员保留原尺寸、格式和 mip。 |
| 材质差异 | 用 MaterialId 间接选择原 MI 的 Material / MaterialVS 参数缓冲区及其中的资源引用。 |
| 美术制作 | 保留原母材和 MI 调参方式，包括 MID 参数更新；编译器自动处理参数布局。 |
| 合批比较 | 参数内容哈希用于相同记录的安全去重；不同参数值通过索引访问消除逐 MI 直接绑定差异，保留绘制状态与资源的严格相等比较。 |
| 分组 | 参数层根据 Shader、布局、Pass 和实际绑定判定兼容性，不要求人工标签。EnvBatch.Source 只用于另行选择的几何 merge；TC 分组只管理集合工作集。 |
| 首轮对象 | 静态、Opaque、无 WPO/PDO、单 Section 的重复道具；其他类型分别扩展和验收。 |
| DX11 | 本方案不以 DX11 为首轮开发或验收目标。 |

采用 TC 是为了避免 Texture2DArray 统一尺寸造成的空间与制作限制。独立贴图资源不会因为加入集合被重采样或复制成同尺寸 Slice。

## 美术完成后的使用流程

1. 按现有规范完成 StaticMesh、普通材质图、贴图和 MI；.ush 函数通过标准材质参数输入获取数据。
2. 正常给组件指定 MI，正常修改 Scalar、Vector 和纹理参数。引擎维护参数缓存与索引映射。
3. 引擎在支持的 Pass 与 VertexFactory 中自动将兼容绘制放入候选组，报告拆组原因；颜色、粗糙度和贴图选择差异保留。
4. 使用 TC 的材质照常通过 Index 选图；无需为了启用参数合批而强制转换普通纹理参数。
5. 在同一游戏视角检查外观、参数热更新与各 Pass 的实际提交和耗时。
6. 若不同模型的几何提交仍是瓶颈，再选择 EnvBatch 区域代理等几何优化，单独验收剔除与 LOD。

TC 命令入口只生成计划与稳定注册表，不修改材质、贴图、模型或关卡。通用 MI 渲染接入已另行实现于源码引擎，普通 MI、原位 MID 热更新和 TC 的独立 DX12 BasePass 首轮闭环已通过；计划器不参与运行时合批。

## 目标数据流程

```mermaid
flowchart TD
    A[原材质图和 MI] --> B[材质编译器生成索引访问代码]
    A --> C[原 MI 参数缓存与 Material UB]
    H[Primitive 或 Instance 与材质槽] --> I[MaterialId 映射]
    I --> C
    C --> G[Shader 按索引读取当前 MI]
    B --> G
    T[普通纹理参数或可选 TC] --> C
    G --> J[兼容 Shader 状态与几何的实例化绘制]
```

四类编号不能混用：

| 编号 | 生命周期与用途 |
| --- | --- |
| TextureId | 注册表持久身份；资产重命名时迁移路径，不改变身份。 |
| MaterialId | 计划器可记录持久外观身份；运行时另经带版本的映射选择有效 MI 参数缓冲区，不能把资产编号直接当 GPU 句柄。 |
| LocalSlot / RecordIndex | TC 工作集位置或运行时索引表位置；由当前构建与映射确定。 |
| Bindless Descriptor Index | 当前 RHI 资源句柄；仅运行时使用，不写入资产作为永久编号。 |

TC 计划注册表采用追加分配。删除成员保留停用槽，重新出现可恢复原槽。压缩槽位需要显式构建新版本，并同时迁移使用它的映射。每个通道预留 slot 0 给与采样语义相符的备用纹理；初期计划中的占位必须在生成资产前落实为真实资源。运行时 MI 参数缓冲区的重建、替换与回收由引擎索引管理器处理。

## 开发阶段与完成条件

| 阶段 | 开发内容 | 完成条件 |
| --- | --- | --- |
| M0 基线与范围 | 固定游戏相机、分辨率、质量档；区分材质差异、几何差异、深度与阴影提交。 | 保存相同视角下的 Draw Call、Draw/RenderThread 毫秒、GPU 毫秒、显存和 mip 数据。 |
| M1 TC 安全基础与稳定计划 | 补齐 TC 销毁同步与非一致描述符索引；实现独立 TC 计划器、稳定注册表、参数规范化与报告。 | C++/UHT 与 Shader 检查通过；重排、删除恢复、参数去重和状态拆组自动测试通过。 |
| M2 通用 MI 参数层闭环 | 接入编译器生成的 Material / MaterialVS 索引访问、Primitive/子绘制映射及共同绑定；保留严格 Draw 兼容性比较。 | 原母材的多个 MI 无需资产转换；不同数值和普通贴图在兼容 Draw 中正确显示；测量实际提交与外观。参数内容去重另做内存优化。 |
| M3 功能与 Pass 扩展 | 接入 MID 热更新、多 Section、实例覆盖、TC 参数、更多 VertexFactory 及各 Pass；补齐缓存失效与资源依赖。 | 原材质制作路径可用；支持矩阵逐项通过，未支持组合保持原绘制；严格绑定比较保持有效。 |
| M4 不同模型区域合批 | 同一兼容材质族按小区域生成代理几何；处理 LOD、剔除、阴影和材质索引。 | 游戏相机移动和遮挡测试中收益成立；剔除退化不抵消提交收益。 |
| M5 制作工具与发布验收 | 接入现有面板，完成增量重建、预览、应用、回退、流送预算与打包检查。 | 美术可完成完整流程；源资产可回退；代表设备和打包版本通过。 |

M2 即采用专用 MaterialId 与材质槽映射，不把整套参数复制到 CPD/PICD，也不占用美术 UV。通用机制使不同母材各自在兼容组内工作，不意味着不同 Shader 或不同渲染状态可以合为一条 Draw。

## M1 当前开发范围

引擎修改集中在 TextureCollection.h、TextureCollection.cpp 和 BindlessResources.ush：

- UObject 销毁时释放集合资源，通过渲染命令 Fence 等待此前访问对象的命令完成。此 Fence 保护 CPU/渲染线程对象生命周期；GPU 资源回收继续遵循 RHI 引用机制。
- ReleaseRHI 显式释放集合 RHI 引用。
- Collection 的描述符访问显式标记 NonUniformResourceIndex；不修改全局 Bindless 索引策略。

项目新增独立的 TextureCollectionBatchPlan 入口，复用材质资产事实但不调用旧 VTAtlas/Array 的 apply 后端：

- 输入源材质列表和可选持久注册表。
- 提取真实 float32 标量、向量与纹理参数；持久化稳定身份和分通道 slot。
- 使用规范记录做参数去重；哈希相同后仍比较完整记录。
- 区分候选材质族、未知状态和不支持的对象；不将候选签名等同于最终 PSO 证明。
- 输出真实 TextureCollection 后端计划、参数行、纹理规格和拒绝原因。
- 注册表另写新文件；默认不覆盖输入，不创建或修改 Content 资产。

M1 不包含共享材质 GPU 参数表绑定、几何替换或实测 Draw Call 下降。这些分别在 M2 到 M4 验收，不能用计划行数代替实际绘制测量。

首批注册表采用 JSON 路径目录，资产重命名的 ID 迁移尚未实现。目标软引用 DataAsset 与运行时工作集在后续阶段接入；当前 JSON 路径不会自动修复资产重命名。

命令入口为 `-run=TextureCollectionBatchPlan`。`-Materials` 必须包含同一注册表范围的完整工作集清单，缺席项会被标为停用，而不是删除源资产；它不是仅更新所选几项的增量接口。每个区域/工作集使用独立注册表。

```powershell
& 'X:\Dev-BuildEngine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' `
  'X:\Dev-ProjectBuilds\Dev01-Workflow\DevKit.uproject' `
  -run=TextureCollectionBatchPlan `
  '-Materials=/Game/路径/MI_A.MI_A,/Game/路径/MI_B.MI_B' `
  '-Report=X:\Dev-ProjectBuilds\Dev01-Workflow\Saved\TCIndexedMaterials\Plan_01.json' `
  '-WriteRegistry=X:\Dev-ProjectBuilds\Dev01-Workflow\Saved\TCIndexedMaterials\Registry_01.json' `
  '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]:bAutoStartServer=False' `
  -unattended -nopause -NoSound
```

上例中的材质路径由实际候选替换。再次构建时读取 `-Registry=...Registry_01.json`，另写新的 `Registry_02.json`；输入与输出必须是不同的绝对 `.json` 路径，输出注册表文件必须尚不存在。`-Help` 可查看参数。使用 NullRHI 且没有有效 SM6 Shader Map 时，命令会报告状态未知并拒绝候选，不把它解释为已完成渲染验证。

命令中的配置覆盖仅用于本次独立进程，关闭不需要的 MCP 自动监听，避免与已打开编辑器的端口冲突；不修改项目或现有编辑器设置。自动化不要附加 `-NoShaderCompile`，本地引擎的编辑器统计初始化仍需要 ShaderCompilerStats。

## M2 已实现的通用 MI 参数绑定

保持原 MI 的参数缓存与编译器生成布局，使用 MaterialId 间接取得其 Material / MaterialVS UniformBuffer。普通 Scalar、Vector、纹理与采样器访问由编译器生成正确的索引读取，不规定一套人工共享母材字段。支持的 Shader 路径绑定共同索引设施，逐 MI 参数差异通过对象/实例映射表达。

运行时保留各 MI 原有 UB，不重新发明统一参数布局。索引绘制绑定同一个场景 IndexedMaterial UB，参数差异在 Shader 内通过索引解析，因此现有动态实例化哈希与严格相等比较可以直接生效。GetDynamicInstancingHash 与 MatchesForDynamicInstancing 没有被放宽或跳过。

相同参数内容去重与 Draw 合批是两项不同能力。M1 计划器已有内容哈希和完整比较；本轮渲染器没有做不同 MI 的 UB 内存去重。相同值与不同值的 MI 均可通过索引绘制进入同一兼容组，UB 内存去重可另行优化。不同 Shader、Static Switch、布局、几何或状态仍拆组。

旧路径直接绑定每个 MI 的 Material / MaterialVS UB。新路径已在 BasePass VS/PS 求值材质前初始化当前 MI，移走兼容绘制中的逐 MI 直接绑定差异。回退绘制通过独立的原 MI CBV 索引与资源依赖记录保持正确参数，Shader 调试替换等路径不会误读源 MI 的布局。

首个验收场景使用同一单 Section Cube 的 64 个普通 StaticMeshActor，直接指定两种不同参数布局母材的 16 个普通 MI。其中两个不同 MI 资产拥有完全相同参数；其余实例包含不同颜色、粗糙度、UV 缩放、纹理尺寸以及 Wrap/Clamp。第二种母材通过 Custom 输入调用引擎 Common.ush 函数，另含 Static Switch。另建真实 TextureCollection 场景，并用普通 MID setter 验证热改参数与换图。不生成替代共享母材。

普通纹理参数保留原采样语义。TC 材质继续使用其支持的共享 Wrap/Clamp Sampler，法线解码与 sRGB 处理遵循原材质代码。空集合、负数、小数和越界 TC 索引在项目接口处拒绝或转换到有效备用槽。

索引访问减少逐 MI 绑定差异，不消除参数读取、纹理采样、带宽和寄存器成本；不同实例选择不同缓冲区时还可能降低访问一致性。必须同时测量 RenderThread 与 GPU 时间。

## M3 普通 Mesh 引擎接入

本轮实际索引链采用：

```text
GPUScene Persistent PrimitiveId
    → 该对象的子绘制映射范围
    → MeshBatch.MeshIdInPrimitive
    → 当前子绘制的运行时参数表行
    → 原 MI 的 Material / MaterialVS UB 句柄
    → 常量及普通纹理或 TC 资源
```

一个 Primitive 可以映射多个子绘制。当前 LocalVF StaticMesh 的 MeshIdInPrimitive 来自 SectionIndex，它不是材质资产槽编号；直接从实际 MeshBatch 取得对应 MI，不按 Section 顺序猜测材质身份。如果不同 LOD 重用同一子绘制键却对应不同 MI/UB，整个 Primitive 回退。复杂多 Section、LOD 与实例覆盖还需逐项验收。

关键接入点：

| 接入位置 | 工作内容 |
| --- | --- |
| IndexedMaterialRendering | 从实际 StaticMeshBatch 建立 Persistent PrimitiveId 与 MeshIdInPrimitive 的 MI UB 映射；键冲突回退。 |
| GPUScene 与 LocalVertexFactory | 复用 GPUScene 对象身份与原实例化 PrimitiveId stream；没有该 stream 的绘制回退。 |
| BasePass VS/PS 与生成的 UB getter | 在材质求值前初始化当前 MI；布局来自原材质编译结果，不由美术维护。 |
| ShaderBaseClasses | 仅在新路径中用共同索引设施替换每 MI 直接 MaterialUniformBuffer 绑定；逐 MI 资源仍须申报与保活。 |
| Mesh Draw Command | 保留 Shader、PSO、几何、Stencil、资源和范围的严格相等比较；哈希只帮助查找。 |
| MaterialRenderProxy / PrimitiveSceneInfo | 参数值变化更新记录；Shader/布局/渲染状态变化重建相关缓存 Draw Command。 |
| RHI 与资源生命周期 | 正确申报每个 MI UB 及其纹理、采样器、TC 等依赖；CBV/SRV/Sampler 非一致索引与旧版本保活一起处理。 |

通用 MI UB 索引是核心开发路径。引擎原有 BindlessAccessible Material UB 与生成 getter 被复用；本轮新增对象/子绘制索引表、VS/PS 材质初始化、共同绑定、回退绑定、非一致 CBV/纹理/采样器索引和依赖追踪。表变化创建新的 SRV 缓冲区，旧表及 UB 资源快照由 GPU Fence 延迟回收，场景共同 UB 的绑定身份保持稳定。

通过标准材质参数输入调用的 .ush 函数可以沿用；直接写固定 register 的 cbuffer、独立 SRV/Sampler 或绕过引擎 Material 访问接口的手写代码，需要适配统一访问接口，否则保留原绘制。Static Switch、Shader permutation、参数布局、PSO、几何与 Pass 不兼容时继续拆组。

参数热更新沿用原 MaterialRenderProxy 的缓存序列与 UB 更新。UB 重建时刷新表中句柄，资源表引用在有序 RHI 命令中抓取，保护原位 UB 更新前的旧资源。CVar 切换会重建组件渲染状态与缓存 Draw Command。后续若增加参数内容去重，必须补齐独立修改某一个 MI 时的写时分离。

M2 保留组件的原 MI、MaterialRenderProxy 与 Material。运行时仅对 DX12 SM6、graphics bindless、GPUScene、Opaque Surface、非 Substrate、非 Nanite、准确的 LocalVF 静态批次启用索引合批。Depth、Shadow、Velocity 仍走原绑定；Masked、透明、骨骼、其他 VF、动态复制批次和缺少 PrimitiveId stream 的组合回退。WPO/PDO 的初始化顺序已覆盖，但当前代码未主动排除，且本轮尚未验收其变形/深度效果；不得据此宣称支持已验证。

原型仍每帧扫描场景静态批次/Primitive，场景共同 UB 首次绑定时登记场景内 MI UB 的完整依赖集合；等待缓存任务也会减少部分并行度。RHI 依赖枚举还会更新纹理的 LastRenderTime，可能让不可见对象的纹理保持活跃。是否改善 RenderThread/GPU 时间与纹理驻留需要独立性能验收，Draw Call 下降本身不能证明加速或省显存。下一步生产优化是增量脏更新、可见兼容组依赖与更细的任务同步。

## M4 不同模型的处理

相同材质绑定不能消除不同 VertexBuffer、IndexBuffer、LOD 和 Section 范围造成的 Draw 边界。重复模型采用实例化；不同模型首先按现有 EnvBatch 小区域生成代理几何。后续若区域代理仍不能满足目标，再评估几何打包、GPU 剔除与多绘制提交。

区域划分保留房间、遮挡和内容加载边界，避免整个关卡合成一个常驻大 Mesh。索引优先使用专用实例/对象元数据；代理几何临时承载索引时先检查空闲第二 UV 分量，VertexColor.A 只适合其精度范围，不能默认补齐到 UV7。

## 内存与加载管理

通用 MI 索引表只保活仍可能被已提交绘制访问的记录，不应永久引用所有项目材质。MI 与纹理仍按对象和区域加载生命周期工作。TC 持久目录使用软引用，当前工作集使用已加载资源和 TC 强引用；撤销工作集引用后按引擎生命周期释放，同一源纹理在多个集合内不应被误算成多份像素拷贝。

生成代理后，只隐藏源 Actor 不会释放其模型、材质和纹理引用。生产应用需要利用现有 Source/Proxy 互斥加载约定卸载源层，源资产保留在磁盘与回退清单中，避免源物件与代理资源长期双份常驻。

Collection 本身不是流送需求反馈系统。工具需要保存来源对象、纹理 UV 密度、纹理组与预算，并验证 cooked build 的 mip 换入换出。采样指定 mip0 不代表流送系统一定已加载 mip0。集合表的逻辑开销为 4 × (成员数 + 1) 字节，显存主要仍由成员实际驻留 mip 和临时更新资源决定。

## 验收矩阵

| 类别 | 必须验证的场景 |
| --- | --- |
| 编号与数据 | 输入重排、增量添加、删除恢复、纹理重命名迁移、slot0、NaN 拒绝、负零规范化、哈希碰撞完整比较。 |
| 采样 | 同一 Draw 混合多个纹理索引、不同尺寸、Color/Normal/Masks、Wrap/Clamp、边界索引；检查 DXIL 非一致索引标记。 |
| 外观 | 固定相机 A/B，近看、远看、运动、阴影、法线、UV 缩放和质量档一致。 |
| 更新 | 参数热改、换图、换 Static Switch、布局版本变化、对象销毁、集合反复重建后 GC。 |
| 多 Pass | BasePass、Depth、Shadow、Velocity 的正确性和实际提交数分别记录。 |
| 性能 | 相同分辨率与质量下记录中位数和波动；比较 RenderThread/GPU 毫秒、Draw Call、显存和剔除退化；排除首次 Shader 编译。 |
| 发布 | 独立开发项目和代表最低设备通过；打包冷启动、流送与重新进入区域通过，再进入引擎/PCB 发布。 |

## 开发与回退边界

引擎源只修改 X:\Dev-BuildEngine。项目代码在 P4 权威工作区维护，构建使用 X:\Dev-ProjectBuilds\Dev01-Workflow 的独立 Binaries/Intermediate，并按本次文件白名单同步 Source。该开发副本的 Content 是共享 junction，M1 不写入其中；后续视觉验收用单独的测试资产位置或真正独立的 Content。

现有运行的 UGS 编辑器不作为新引擎功能的验证程序。引擎功能完成后通过正式 Installed Build、P4 pin 和匹配 PCB 分发；本开发方案不隐式发布、提交或替换 UGS 二进制。

每阶段保留源资产与原渲染路径，优化路径支持关闭。字段、表结构和布局版本同步更新，避免旧几何引用新槽位；跨阶段更新按完整资源组切换。

## 当前验证记录

- M1 开发前：P4 主工作区无 opened 文件，无待 resolve；引擎已有其他修改予以保留。M2 期间存在并发 CL166 等无关工作；本任务保留这些修改，未写主项目 Content 或操作主 UGS 编辑器。
- 首批代码：TC 生命周期、非一致描述符索引、独立 TC 计划器和六组自动化测试已实现。
- 引擎编译：UnrealEditor 的 Engine 模块 C++/UHT 验证成功。
- Shader：从实际引擎源码提取 Collection helper，D3D PS/VS SM6.6 与无 NURI 对照均编译成功；补丁 DXIL 为 nonUniformIndex=true，对照为 false。Vulkan typed-array 分支仅做 DXIL 语法验证，不代表 SPIR-V 验收。
- 项目编译：独立 Dev01-Workflow 副本中的 DevKitEditor 构建成功；本次新增源码按五文件白名单同步并保存 SHA256 清单。
- 自动化：DevKitEditor.MaterialBatch.TextureCollection 六组全部成功，失败 0，未运行 0，进程退出码 0。结果见独立副本 Saved/TCIndexedMaterials/Automation/index.json。
- 命令入口：独立副本的 NullRHI 实际执行成功，退出码 0；读取注册表后另写副本，前后 SHA256 一致，计划明确为 TextureCollection 后端。该环境缺少有效 SM6 材质 Shader Map，输入基础材质按设计以 Unknown render/permutation state 拒绝，未生成 GPU 资源。
- M2 源码：索引表、共同 UB 绑定、VS/PS 参数选择、普通/回退资源依赖和缓存更新已实现。完整 UnrealEditor 与依赖模块构建成功；最后的 proxy 资格修复增量构建成功。
- 普通 MI：独立场景 64 个同模型、两种母材布局、16 个原 MI，BasePass 17 → 4；1600×900 A/B 逐像素差异为 0。
- 原位 MID：先绑定并渲染 30 帧，再用原 setter 改 Scalar/Vector/Texture；更新后基线路径 18 次、索引路径 4 次，A/B 像素差异为 0，热改效果确实显示。
- TC：原生 TC 材质图、8 个 TextureIndex MI、32 个同模型，BasePass 8 → 1；像素差异为 0。
- 其他 Pass：普通场景 PrePass 1 → 1、ShadowDepths 2 → 2，保留原路径，没有宣称所有 Pass 同时降至同一 Draw。
- RHI Validation：普通 B、原位 MID_B、TC_B 三次实际启用验证，均 exit0、无 RHI/Shader/fatal/ensure 错误，画面与正常 B 完全一致。全新 TC 资产创建在加载/编译完成和 warmup 后也以 RHI Validation exit0；首次立即退出的异常日志保留在报告中。
- GPU/RenderThread 时间和显存：未做隔离性能基准，不能据上述提交数推断改善。主 UGS 编辑器同时运行；本原型还存在逐帧扫描、完整场景依赖和同步开销。

当前交付为 M2 的 Opaque LocalVF BasePass 闭环及 M3 的 MID/TC 首轮验证，不代表所有材质类型、Pass、复杂 LOD 或生产打包验收已完成。运行使用 `r.Material.IndexedUniformBuffers 1`，默认 0；运行时切换重建缓存绘制，Shader 编译支持不依赖此开关。现有 UGS Installed Build 尚未包含本次源码改动。

完整实测、源码 SHA256、运行日志、真实截图与复现脚本见 [独立 DX12 验证报告](X:/Dev-ProjectBuilds/IndexedMIValidation/Evidence/ValidationReport.md)。

验证产物位于 [独立项目验证目录](X:/Dev-ProjectBuilds/Dev01-Workflow/Saved/TCIndexedMaterials/Automation/index.json) 和 [Shader helper 验证记录](X:/Dev-BuildEngine/Saved/TCIndexedMaterials/ShaderValidation/ValidationResults.json)。自动化使用 NullRHI 验证计划逻辑，Shader helper 检查生成指令；两者不代表实际 DX12 画面、资源反复卸载或打包验收。

CLI 输出示例见 [实际计划 JSON](X:/Dev-ProjectBuilds/Dev01-Workflow/Saved/TCIndexedMaterials/Smoke_Plan_Retry.json)，构建记录见独立副本 Saved/TCIndexedMaterials/Project_Build.log。

## 源码依据

- [TextureCollection 资源与生命周期](X:/Dev-BuildEngine/Engine/Source/Runtime/Engine/Private/TextureCollection.cpp)
- [Collection Shader 查表](X:/Dev-BuildEngine/Engine/Shaders/Public/BindlessResources.ush)
- [普通材质 Draw 绑定](X:/Dev-BuildEngine/Engine/Source/Runtime/Renderer/Private/ShaderBaseClasses.cpp)
- [Mesh Draw Command 合批比较](X:/Dev-BuildEngine/Engine/Source/Runtime/Renderer/Private/MeshPassProcessor.cpp)
- [现有材质审计](X:/Project/YogProject/Dev01/Source/DevKitEditor/MaterialBatch/MaterialBatchMaterialAudit.cpp)
- [现有分组与索引规范](UE58_材质母材与EnvBatch合批备忘录.md)
