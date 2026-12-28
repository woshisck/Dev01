# Dev01 · Management simulation (模拟经营)

## Current direction · 2026-12-15

The user changed the gameplay goal of this existing UE 5.8 project. Build the management simulation here in `DevKit.uproject`. The design reference is [模拟经营·第四天灾 / 方舟商埠](https://github.com/GGGgza/TheFourthCalamity/tree/main/docs/GameDesign). The working question is how a player in the ark's slums can pay today's fees and still afford tomorrow's stock. Procurement, production, selling and payment connect that decision to time, space and staff.

1. Start with the [simulation baseline](Docs/BuildMode/模拟经营开发基线.md) and [progress record](Docs/BuildMode/模拟经营进度.md). Use the latest user task to select a feature. The reference plan starts with one complete shop transaction.
2. For implementation, check the relevant [BuildMode material](Docs/BuildMode/README.md), the map's active game mode, and the code and assets actually present in this checkout. Confirm the version before assuming a system is absent or building a second one.
3. Record the trigger, owner of each changed value, failure path and evidence. A design, a prototype, a successful build and an observed playthrough are different kinds of evidence.

The old action game, combat deck, dungeon milestones and dated look-development tasks are historical context. Their old “current” labels and P0 lists do not set simulation priorities. Preserve compatible systems and art. Check old [combat maintenance notes](Docs/99_归档/Dev01战斗与卡组维护记录.md) only for work touching those systems. The engineering, verification and distribution rules below still apply.

## Playtest Main

For the Night Raven and Demon Castle game, [PlaytestMain.bat](PlaytestMain.bat) is the single playable entry point. Double-click it to start the TideLane campaign. Start new feature branches from this mainline and run the default campaign before merging. Keep focused previews and QA cases behind [explicit launch options](Docs/BuildMode/Guides/GameFlow01.md) with separate test saves. Use the same launcher for future additions.

## Engine, P4, Cloud Build, and UGS Distribution

Dev01 uses a customized UE 5.8 source engine, but UGS clients do **not** receive or build the complete engine source. The development and distribution chain is:

```mermaid
flowchart LR
    A["Source engine development<br/>X:\Dev-BuildEngine"] --> B["Local compile and visual validation"]
    B --> C["Source-free Installed Build"]
    C --> D["P4 Engine stream<br/>//Dev01Engine/main"]
    D --> E["Read-only Engine import<br/>inside //Dev01/main"]
    E --> F["Cloud project/plugin build"]
    F --> G["UGS project PCB"]
    G --> H["One UGS workspace per teammate"]
```

The core boundary is:

- The local workstation develops, compiles, visually validates, and publishes the customized UE 5.8 engine.
- P4 stores the complete project, the source-free Installed Build, the UGS PCB, and the UGS self-update package.
- The cloud build agent uses the imported Installed Build to compile project and plugin modules. It does not rebuild the complete Unreal Engine.
- GitHub carries project code and approved text files only. It must not receive Unreal Engine source, project assets, Engine binaries, PCB archives, or generated build output.
- Teammates use UGS and one personal main workspace. They do not need engine source, a separate Engine workspace, or a local DevKitEditor build.

### Authoritative Roots and Roles

| Role | Path or depot | Rule |
| --- | --- | --- |
| Editable UE 5.8 source | `X:\Dev-BuildEngine` | The only authoritative engine source tree. Renderer, Shader, material-interface, stylized-lighting, and UGS source changes belong here. |
| Project Git worktree | `X:\Project\Dev01` | Project code collaboration and GitHub-side maintenance. Do not publish complete Engine source to GitHub. |
| Local P4/UGS validation workspace | `X:\Project\YogProject\Dev01` | Complete project plus the read-only imported source-free Engine. Use it for P4/UGS acceptance, not engine-source development. |
| Local UGS checkout/install | `X:\Project\YogProject\UnrealGameSync` | UGS client and local self-update validation. |
| Local release pipeline | `X:\Dev-BuildPipeline\Dev01` | Builds and prepares the source-free Installed Build and its release metadata. |
| Canonical Installed Build output | `X:\Dev-InstalledBuilds\UE_5.8_Dev01\Windows` | Local source-free engine product before publication. |
| Isolated Engine publish stage | `X:\Dev-EnginePublishStage\UE_5.8_Dev01\Engine` | Exact Engine payload staged for P4 publication. |
| Cloud P4 workspace | `C:\Project\Dev01-P4` | Cloud-side project sync and project/plugin compilation. |
| Cloud build automation | `C:\BuildAgent\Dev01` | Project build, validation, PCB packaging, and publication entrypoints. |

`X:\Project\YogProject\Dev01\Engine` is **not** the editable source engine. It is the source-free Installed Build imported for UGS. Never make engine feature changes there and never treat its files as the authoritative source of Renderer or Shader work.

### P4 Layout

| Depot path | Contents |
| --- | --- |
| `//Dev01/main` | Complete Dev01 project, code, configuration, assets, UGS configuration, and release metadata. |
| `//Dev01Engine/main` | Source-free UE 5.8 Installed Build used by the project and UGS clients. |
| `//Dev01Binaries/UGS/++Dev01+main-Editor.zip` | Precompiled project and project-plugin Editor binaries (PCB). It does not contain the complete Engine again. |
| `//Dev01Binaries/Tools/UnrealGameSync/Release.zip` | UGS installer/self-update package. |

The project stream must import an explicit Engine changelist:

```text
import Engine/... //Dev01Engine/main/...@<EngineCL>
```

Never change this to follow `#head`. The project changelist, imported Engine changelist, PCB code changelist, and BuildId must remain traceable as one tested release set.

### Choosing the Correct Engine

For engine feature, Renderer, Shader, material-interface, or stylized-lighting work, compile and launch the source engine:

```powershell
& 'X:\Dev-BuildEngine\Engine\Build\BatchFiles\Build.bat' DevKitEditor Win64 Development '-Project=X:\Dev-ProjectBuilds\Dev01-Workflow\DevKit.uproject' -WaitMutex
& 'X:\Dev-BuildEngine\Engine\Binaries\Win64\UnrealEditor.exe' 'X:\Dev-ProjectBuilds\Dev01-Workflow\DevKit.uproject'
```

Do not launch `X:\Project\YogProject\Dev01\Engine\Binaries\Win64\UnrealEditor.exe` to develop or compile full engine-source changes. That executable is the UGS/Installed Build version and is appropriate only for distribution acceptance and teammate-equivalent testing.

Do not compile source-engine project/plugin DLLs into the UGS main workspace. Use an independent development project with its own Binaries and Intermediate. The local copy above shares Content via junctions, so asset writes are still shared and require separate review. Keep the source snapshot current through a reviewed whitelist, not an unconditional mirror.

Before an engine release, use the source engine to open the independent development project's `DevKit.uproject` and manually validate the requested rendering or gameplay effect. Confirm that there are no module-version errors, Shader failures, crashes, or broken asset references before starting publication.

### Engine Release Flow

An engine-source or engine-Shader update requires the full chain below:

1. Inspect both source-engine Git state and project P4 state. Preserve unrelated local changes and identify ownership before staging or opening files.
2. Modify and compile only in `X:\Dev-BuildEngine`.
3. Open the independent development copy of `DevKit.uproject` with the source-engine `UnrealEditor.exe` and complete visual/runtime acceptance locally. Never overwrite the UGS main workspace's binary set for this validation.
4. Validate the local release pipeline:

   ```powershell
   powershell -ExecutionPolicy Bypass -File X:\Dev-BuildPipeline\Dev01\test_dev01_release_pipeline.ps1
   ```

5. Generate the Installed Build:

   ```powershell
   powershell -ExecutionPolicy Bypass -File X:\Dev-BuildPipeline\Dev01\start_ue58_installed_build.ps1
   ```

6. Publish the isolated, source-free Engine payload to a new submitted changelist under `//Dev01Engine/main`.
7. Verify the Engine payload and its BuildId, then pin `//Dev01/main` to that exact Engine changelist and update the project release marker.
8. Let the cloud build agent sync the pinned project and compile DevKit, DevKitEditor, DevKitShaders, and all formal project/plugin Runtime and Editor modules with the Installed Build.
9. Publish a matching PCB to `//Dev01Binaries/UGS/++Dev01+main-Editor.zip`, then run `p4 verify -q` on the archive.
10. Use a clean teammate-equivalent UGS workspace to sync, download the PCB, and open the project without compiling locally. Save the UGS state/log and editor startup log as acceptance evidence.

The Installed Build includes the Editor executable and engine DLLs, runtime Content, `.usf`/`.ush` Shader sources, Python runtime, required public headers/BuildRules, and Installed Build/version metadata. It must exclude the complete private Engine source tree, Epic Git history, local caches/Saved data, unnecessary Intermediate output, and debug PDBs not explicitly required by the release contract.

`X:\Dev-BuildPipeline\Dev01\README.md` documents the local binary pipeline. Some of its project-PCB stages are retained for bootstrap/audit history; the production project/plugin build and PCB publication are cloud responsibilities. Do not combine the local legacy PCB flow with the cloud flow unless the release procedure has been deliberately reconciled and revalidated.

### Project-Only Update Flow

Project or project-plugin code changes do not require a new Engine publication:

```text
GitHub/P4 project code update
-> cloud project/plugin compile
-> matching PCB publication
-> UGS update and launch validation
```

Do not rebuild or republish `//Dev01Engine/main` unless the Engine payload, engine Shader source, or the Engine/project binary contract actually changed.

### Cloud Build and PCB Contract

The cloud server at `124.223.187.156` is the P4 authority, project build node, and UGS distribution node. Its routine build must use the published Installed Build and must not compile the complete Unreal Engine source.

Current cloud entrypoints are expected under `C:\BuildAgent\Dev01`, including:

```powershell
powershell -ExecutionPolicy Bypass -File C:\BuildAgent\Dev01\dev01_ci_project_build.ps1 -Force
powershell -ExecutionPolicy Bypass -File C:\BuildAgent\Dev01\dev01_publish_ugs_binaries.ps1
```

The known stable project-build policy is low concurrency with `-MaxParallelActions=2`, `-NoUBA`, and `-UsePrecompiled`. Treat the actual cloud scripts and their logs as authoritative for a production run; if cloud access is unavailable, do not claim the current task, scheduler, disk, cache, or BuildId gate has been independently verified.

The PCB contains project and project-plugin binary output such as `Binaries/Win64`, `Plugins/*/Binaries/Win64`, and required platform binary folders. It must not package the complete Engine. `Build/UnrealGameSync.ini` provides the authoritative `ZippedBinariesPath`.

The PCB depot changelist description must contain the UGS-recognized code/project changelist, for example:

```text
[CL 00000083] Cloud-built DevKitEditor ...
```

The PCB depot changelist, the bracketed UGS code changelist, and the Engine changelist are different concepts and do not have to be the same number.

### BuildId Invariant

The authoritative BuildId comes from:

```text
Engine\Binaries\Win64\UnrealEditor.modules
```

The same BuildId must appear in all formal release manifests, including:

- `Binaries\Win64\DevKitEditor.target` under `Version.BuildId`.
- `Binaries\Win64\UnrealEditor.modules`.
- Every formal `Plugins\...\Binaries\Win64\UnrealEditor.modules` included in the PCB.

The cloud build and publish scripts must restore authoritative P4 Engine manifests, normalize project/plugin metadata after compilation, scan every formal module manifest, and refuse publication on any mismatch. A “Missing DevKit Modules” or “built with a different engine version” dialog is normally a release-contract failure between Engine and PCB; do not click **Yes** and rebuild locally as the teammate fix.

### Teammate UGS Workflow

Each teammate should have one personal P4 user/ticket and one personal main workspace. The normal workflow is:

1. Install P4V and authenticate to P4.
2. Run `SetupDev01UGS.bat` or use `Dev01_Menu.bat` from the workspace.
3. Let UGS sync `//Dev01/main`, including the Engine imported at the pinned changelist.
4. Let UGS select and unpack the PCB that matches the selected project/code changelist.
5. Launch `<Workspace>\Engine\Binaries\Win64\UnrealEditor.exe` and open `<Workspace>\DevKit.uproject`.

Teammates should not need the Engine source, Visual Studio engine compilation, a second Engine workspace, manual DLL copying, or local recovery builds.

UGS prevents a second launch of the same project while its Editor is starting or running. It activates the existing window instead, protecting the exclusive `Saved/Search/FileInfo.db` Asset Search database from cross-process contention and repeated `disk I/O error` logging.

### GitHub and P4 Boundary

- P4 is authoritative for the complete Unreal project, assets, `Build/` release metadata, the Installed Engine, and PCB archives.
- GitHub is the project code/text collaboration mirror. Synchronization must be whitelist-based and dry-run/audit capable.
- GitHub-eligible content may include `Source`, approved `Config`, project/plugin source, text build scripts, and reviewed documentation.
- Never upload `Engine`, `Content` assets, `Binaries`, `Intermediate`, `Saved`, PCB ZIP files, or complete Unreal Engine source/binaries to the project GitHub repository.
- Git-to-P4 reconciliation must not delete P4-only UGS configuration, Engine import state, assets, or release markers.

### Distribution Maintenance Safety

Before any Engine, project-stream, cloud-build, PCB, UGS, or Git/P4 bridge maintenance:

1. Run `p4 opened`, inspect pending changelists, and run `p4 resolve -n` where relevant.
2. Confirm the current `//Dev01/main` head, `//Dev01Engine/main` head, pinned Engine import, PCB revision/description, and release marker.
3. Inspect Git status in every source worktree that will participate. Never mix unrelated user changes into a maintenance commit or changelist.
4. Do not create a new numbered changelist until existing opened files and ownership are understood. Do not place maintenance files into a default changelist that already contains unrelated assets.
5. Do not submit, sync over, revert, delete, or reconcile unrelated user work.
6. Distribution maintenance does not authorize changes to character rendering, stylized lighting, gameplay, or content assets. Make those changes only under a separate explicit feature request and validate them first in the source engine.

The project currently uses `Build/Dev01EngineRelease.txt` as its checked local release marker. Some older pipeline documentation refers to `Build/Dev01EngineRelease.json`; do not recreate, delete, or switch marker formats implicitly. Reconcile and version the marker contract deliberately before the next Engine release.

### Verified Distribution Snapshot (2026-07-19)

This is a dated checkpoint, not a permanent configuration. Refresh it from live P4 and local manifests before every release:

- Project head: `//Dev01/main` CL83.
- Engine head: `//Dev01Engine/main` CL76.
- Project Engine import: `Engine/... <- //Dev01Engine/main/...@76`.
- Project release marker: `Build/Dev01EngineRelease.txt`, pinned Engine CL76.
- PCB: `//Dev01Binaries/UGS/++Dev01+main-Editor.zip#12`, submitted in P4 CL84 for `[CL 00000083]`.
- UGS self-update: `//Dev01Binaries/Tools/UnrealGameSync/Release.zip#8`, P4 CL85. This release prevents duplicate same-project Editor launches and writes BOM-free `Deployment.json` metadata.
- Engine, DevKitEditor target, project modules, and scanned formal plugin modules use BuildId `792eec68-5f82-4e2f-852a-66474164b377`.
- Source engine: branch `5.8`, Git HEAD `6673776aad735f49a5ce3bbed474ffcc701e7a8e`, with local engine/Shader/UGS modifications present; preserve them as authoritative local work.
- The local P4 default changelist contained unrelated character-material, outline, lighting-built-data, and test-map assets during this check. It was not used for this guide update, and no numbered changelist was created.

## Existing editor tools

### Unified Tool Workflows (2026-09-20)

- Editor entry: `YogTool -> 开发工作台` or the `开发工作台` toolbar button. The existing material, surface, scene, and gameplay tools are embedded as ordered steps; legacy tool tab IDs remain available under the advanced menu.
- The workbench lives inside Unreal as a dockable Slate panel. `YogTool -> 构建、发布与数据整理` opens the operations page in that same panel, not an external workbench window. Module / P4 / duplicate-log checks run asynchronously and display results in-editor.
- `Dev01_Workflow.bat` (also option 0 in `Dev01_Menu.bat`) is only a fallback helper for tasks requiring a closed editor, not the primary workbench. Neither entry implicitly submits changes. Reports/run logs live in `Saved/WorkflowHub`.
- Canonical tool/navigation/path data: `Build/Dev01WorkflowCatalog.json`. Read `Docs/Dev01_Workflow_Guide.md` before extending workflow or cleanup behavior.
- Asset organization uses local `Dev01WF_*` Content Browser collections. Keep original asset package paths and authoritative runtime records; do not infer unused assets from duplicate names or generated components.
- Cleanup is preview-first, limited to old byte-identical generated text in approved Saved folders, with a recoverable archive manifest. Preserve crash-recovery records, backups, autosaves, saves, screenshots, binaries, and release artifacts.
- The old local Engine publisher depends on a Prepared PCB/JSON marker contract. The workbench exposes this as a manual release handoff until reconciled with the cloud pipeline; do not call it as an unconditional one-click release.

## Shared engineering conventions

- Keep GameplayTags in their owning dictionaries under `Config/Tags`. Use `Config/DefaultGameplayTags.ini` for global settings and redirects. Review migration reports before applying asset changes.
- Confirm which inventory, currency, clock and save data the active map uses. The older rune grid, run gold and combat timing have different lifetimes from trade stock, available credit and the business day.
- Preserve legacy asset loading and save compatibility. Use [technical references](Docs/04_开发实现与系统文档/README.md) for the relevant editor, UI, rendering, or persistence work.

## Unreal Project Notes

- Project: `DevKit.uproject`
- Engine: Unreal Engine 5.8
- Runtime code: `Source/DevKit`
- Editor commandlets/tools: `Source/DevKitEditor`
- Gameplay tags: `Config/Tags` and `Config/DefaultGameplayTags.ini`
- Main assets: `Content`
- Documentation: `Docs`

## Working Rules

- Run a UE5.8 compile/build validation before finishing each task, unless the user explicitly says not to compile for that task.
- Read relevant code and local docs before editing.
- Use existing systems, naming, and asset conventions.
- Keep changes scoped to the requested behavior.
- Do not revert unrelated user changes.
- Use `rg` for search.
- Use `apply_patch` for manual code/text edits.
- Avoid destructive commands unless explicitly requested.

## Verification

- Compile/build-validate at task completion by default, and always before any upload, push, or final handoff of code/config changes.
- For Unreal builds, prefer `CompileAndOpen.bat` when opening the editor is acceptable.
- For build-only checks, use the UE 5.8 `Build.bat` path available on this machine.
- If a full build is too expensive or blocked, run targeted searches/checks and clearly state what was not verified.

## Communication

- Explain gameplay changes by describing the actual trigger chain or data flow.
- For reviews, list concrete findings first with file and line references.
- Keep summaries concise: changed files, behavior change, and verification result.
