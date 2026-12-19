# Retiring RetroFS: what RetroHub is, and what else still uses RetroFS (2026-12-19)

Question from Ronny: RetroFS (the C# storage library and servers; its code was imported into RetroIO on 2026-09-03)
could be retired. What is RetroHub, does it still need RetroFS, and if it is kept, how would it move onto RetroIO?

Paths below are given from the development folder on Ronny's machine (for example `Ronny/RetroFS`,
`RCL/RetroIO`). Every fact here was read in the code or git history, or measured by a build, on 2026-12-19,
unless it is marked NOT VALIDATED.

## Short answer

- **RetroHub** is a web application for browsing, editing and running retro disk images in a browser (C64,
  Dragon, CoCo), with multi-user accounts on Azure. It is three repositories, all on Azure DevOps, all quiet
  since 2025-12-01/02. Only its backend uses RetroFS.
- **It does not build today.** The backend's working tree has uncommitted work (16 new files, 9 changed files,
  saved around 2026-06-30) that uses a RetroFS member removed on 2026-06-28. The last commit was not built
  (building it would mean changing or copying the checkout).
- **RetroIO no longer has the layer RetroHub is built on.** 20 of the 26 RetroFS types RetroHub uses exist in
  RetroIO under the names in the rename map. The other 6 (`RetroVFS`, `MountInfo` and four volume providers) were
  removed from RetroIO on purpose on 2026-11-29 and replaced by "file sources". Moving RetroHub means rewriting its
  mount layer, not just renaming.
- **Nothing else on the disc builds against RetroFS.** What remains is files inside the RetroFS folder that other
  tools point at: one test image that exists nowhere else, the migration tools, and some paths in documents.
- **RetroIO has everything RetroFS has except what was deliberately left or removed.** All 34 RetroFS projects are
  in the rename map; the only two RetroFS commits after the import (NDFS, 2026-10-20) are in RetroIO.

## 1. What RetroHub is

Read from its READMEs, `CLAUDE.md` files and git logs.

| Repository (folder) | Remote | Commits | Last commit | What it is |
|---|---|---|---|---|
| `Ronny/RetroHub` | Azure DevOps `ronnyha/RetroHub/_git/RetroHub` | 11 | 2025-12-01 | Plans, sprint test plans and results, setup notes (Auth0, MCP). No code. |
| `Ronny/RetroHub-Backend` | Azure DevOps `ronnyha/RetroHub/_git/Backend` | 11 | 2025-12-01 | .NET 9 Web API (`RetroHub.Api`) and its tests. |
| `Ronny/RetroHub-Frontend` | Azure DevOps `ronnyha/RetroHub/_git/Frontend` | 23 | 2025-12-02 | React 19 + TypeScript + Vite web app (Monaco editor, hex editor, MUI, SignalR). |

What the product does, from the README: mount disk images (D64, D71, D81, VDK, DSK, TAP) and TNFS shares, browse
them as folders, edit BASIC or assembly in a browser editor, run programs in browser emulators (C64, Dragon,
CoCo), with per-user collections, an admin dashboard and Azure storage.

Only the backend uses RetroFS. The frontend talks to the backend over HTTP (`axios`, `@microsoft/signalr` in
`package.json`) and has no RetroFS code.

The backend in brief:

- `Services/UserVfsService.cs` keeps one RetroFS `RetroVFS` per user, registers the disk-image drivers (Commodore,
  PC floppy, Dragon VDK and DSK, NDFS, BSD FFS) and the volume providers (native folder, disk image, TNFS,
  Econet), and mounts and unmounts volumes.
- `Services/FileOperationService.cs` reads and writes files through `RetroVFS.GetProvider(volumeId)`.
- Mount records go to Azure Table storage, or to memory when no Azure connection string is set.
- The mount types are: disk image, native folder, TNFS, Econet, Azure blob and NDFS over the network. Only four of
  them get a provider in `RegisterStandardProviders`: there is no provider for "azure" or "ndfs", so read from the
  code, mounting those two finds no provider. What it does when run is NOT VALIDATED.

## 2. Does it build today?

Built in place on 2026-12-19: `dotnet build RetroHub.Backend.sln -nodeReuse:false` in `Ronny/RetroHub-Backend`.

Result: **2 errors**, both in `RetroHub.Api/Services/Auth0RetroIdpBridge.cs`:

```
Auth0RetroIdpBridge.cs(150,37): error CS1061: 'EconetUserProfile' does not contain a definition for 'AcornUsername'
Auth0RetroIdpBridge.cs(166,46): error CS0117: 'EconetMetadataKeys' does not contain a definition for 'AcornUsername'
```

Why:

- The checkout is not the last commit. It holds uncommitted work: 9 changed files (145 lines added, 81 removed,
  including the `.csproj`, which adds the RetroFS Econet and RetroIDP projects to the four in the commit) and 16 new
  files (controllers for users, protocols and the user profile, `Auth0RetroIdpBridge`, `RetroFsManagementClient`,
  mount credential protection, and their tests). The `.csproj` was last saved 2026-06-30.
- RetroFS removed `EconetUserProfile.AcornUsername` and `EconetMetadataKeys.AcornUsername` on 2026-06-28 (commit
  4a20d80, "Fix Econet *CAT* and align file server with PiFS protocol analysis").
- So the uncommitted RetroHub work and RetroFS have drifted apart.

Not built: the last commit (8b19058, 2025-12-01) on its own. That needs the uncommitted work moved aside or a
second copy of the checkout, and neither is allowed without Ronny.

No new `bin` or `obj` folder was left (71 existed before the build, 71 after); the build used `-nodeReuse:false`.

## 3. Each RetroFS type RetroHub uses, and its RetroIO equivalent

Method: every public type declared in `Ronny/RetroFS/src` (602 names) was matched against every word in
RetroHub's C# files (committed and uncommitted). 27 names match; `UsersController` is RetroHub's own class, which
leaves 26 RetroFS types. Each type's RetroFS namespace was mapped with the rules in
`RCL/Migration/tools/rename-map.json` (longest old prefix wins), and the type was then looked for in `RCL/RetroIO/src`
under the mapped namespace.

Types reached only through `var` or method calls (for example what `RetroVFS.GetProvider` returns) are not in this
list, so it can be incomplete.

### Present in RetroIO under the mapped name (20)

| RetroFS type | RetroFS project | RetroIO namespace | RetroIO package |
|---|---|---|---|
| `CommodoreDiskDriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `DragonDskDriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `DragonVdkDriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `FfsDriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `PcFloppyDriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `T64DriverProvider` | RetroFS.Local | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `DriverFactory` | RetroFS.Local | `RetroIO.Storage.Local` | RetroIO.Storage.Local |
| `PartitionDetectionService` | RetroFS.Local | `RetroIO.Storage.Local.Partitions` | RetroIO.Storage.Local |
| `PartitionInfo` | RetroFS.Local | `RetroIO.Storage.Local.Partitions` | RetroIO.Storage.Local |
| `NdfsDriverProvider` | RetroFS.NDFS | `RetroIO.Storage.Ndfs.Drivers` | RetroIO.Storage.Ndfs |
| `UrnContext` | RetroFS.Core | `RetroIO.Storage.Core` | RetroIO.Storage.Core |
| `IRetroIDP` | RetroFS.RetroIDP | `RetroIO.Identity` | RetroIO.Identity |
| `JsonRetroIDP` | RetroFS.RetroIDP | `RetroIO.Identity` | RetroIO.Identity |
| `RetroUser` | RetroFS.RetroIDP | `RetroIO.Identity` | RetroIO.Identity |
| `EconetMetadataKeys` | RetroFS.Protocols.Econet | `RetroIO.Protocols.Econet.FileServer.Users` | RetroIO.Protocols.Econet |
| `EconetUserProfile` | RetroFS.Protocols.Econet | `RetroIO.Protocols.Econet.FileServer.Users` | RetroIO.Protocols.Econet |
| `EconetSettingsDto` | RetroFS.Management.Contracts | `RetroIO.Management.Contracts` | RetroIO.Management.Contracts |
| `TnfsSettingsDto` | RetroFS.Management.Contracts | `RetroIO.Management.Contracts` | RetroIO.Management.Contracts |
| `UpdateEconetSettingsRequest` | RetroFS.Management.Contracts | `RetroIO.Management.Contracts` | RetroIO.Management.Contracts |
| `UpdateTnfsSettingsRequest` | RetroFS.Management.Contracts | `RetroIO.Management.Contracts` | RetroIO.Management.Contracts |

`EconetMetadataKeys` and `EconetUserProfile` are present, but RetroIO does not have the `AcornUsername` member
that RetroHub's uncommitted code wants either: RetroFS removed it on 2026-06-28, before the import was taken
(`git log -S AcornUsername` in RetroIO shows only the import commit).

For these the move is a rename of `using` lines and project references. That the members RetroHub calls still have
the same signatures in RetroIO is NOT VALIDATED: it would show at the first build.

### Removed from RetroIO (6)

RetroIO commit af1e65fd (2026-11-29), "Old storage layer removed: RetroVFS, VfsCore, MountRegistry, IVolumeProvider
and every volume provider; DiskImageFileSource keeps the disk image opening rule; ...", deleted these (74 files,
13 525 lines removed):

| RetroFS type | What RetroHub does with it | What RetroIO has instead |
|---|---|---|
| `RetroVFS` | One per user: `Mount`, `Unmount`, `GetProvider`, `RegisterProvider` | No per-user mount table. `CompositeVfsFileSystemBackend` (RetroIO.Storage.Providers) joins several sources into one tree behind `IFileSystemBackend`. |
| `MountInfo` | Result of `RetroVFS.Mount` | None by that name. |
| `DiskImageVolumeProvider` | Disk image mounts | `DiskImageFileSource` / `DiskImageFileSourceKind` (RetroIO.Storage.Local) |
| `NativeVolumeProvider` | Native folder mounts | `LocalFolderFileSourceKind` (RetroIO.Storage.Providers) |
| `TnfsVolumeProvider` | TNFS mounts | `TnfsFileSourceKind` (RetroIO.Storage.Providers) |
| `EconetVolumeProvider` | Econet mounts | `EconetFileSourceKind` (RetroIO.Storage.Providers) |

RetroIO also has file source kinds for Azure blob (`AzureBlobFileSourceKind`, RetroIO.Storage.Azure), FTP, SFTP,
ZIP and COSMOS. It has none named for NDFS over the network, the one RetroHub type that also had no provider.

So `UserVfsService` and `FileOperationService` would have to be rewritten around `IFileSourceKind` / `IFileSource`
and a backend per user. That is a redesign of RetroHub's mount layer. How much of RetroHub's API (volume ids, mount
URNs, partitions) the file sources can carry as they are is NOT VALIDATED.

## 4. Everything else on the disc that still uses RetroFS

Searched the whole development folder for `RetroFS` in `.csproj`, `.sln`, `.slnx`, `.props`, `.targets` and
`.config` (nuget.config) files, `using RetroFS` in C#, RetroFS NuGet packages (`RetroFS*.nupkg`, and the user's NuGet
cache), and paths to the RetroFS folder or its Azure repository in scripts, settings and documents.

### Builds against RetroFS

| Where | What |
|---|---|
| `Ronny/RetroHub-Backend` | The only one: six RetroFS project references in `RetroHub.Api.csproj` (four committed, two uncommitted). |

No `.sln`/`.slnx`, `nuget.config` or package reference outside RetroFS names it, no `RetroFS*.nupkg` exists outside
RetroFS, and the NuGet cache has no `retrofs*` package.

### Uses files inside the RetroFS folder

| Where | What it points at | Copy elsewhere? |
|---|---|---|
| `RCL/Migration/tools/rename.py`, `update-map-shas.py`, `rename-map.json`, and `RCL/Migration/Manual tests - START HERE.md` | The RetroFS checkout as the migration's source, its `.editorconfig`, and `demo/test-images` | Only needed to run the migration again. |
| norskdata-ndfs `ndfs-py/tests/test_bit_file_ordering.py` (seen in the copy inside nd100x) | `RetroFS/demo/test-images/ndfs/BIGDISK0-L.IMG` | Yes: the same file in `RCL/RetroIO/src/tests/demo/test-images/ndfs/` |
| norskdata-ndfs `ndfs-c/tools/ndtool/README.md` | `RetroFS/libs/ndfs-c` | That folder no longer exists in RetroFS; the README line is already out of date. |
| `Ronny/brand-concepts/src/page_solid.py` | RetroCommander and RetroServe logos in RetroFS | Yes: byte for byte the same as `RCL/RetroCommander/.../RetroCommander.svg` and `RCL/RetroServer/.../RetroAdmin.svg` |

The RetroFS test images, file by file against `RCL/RetroIO/src/tests/demo/test-images` (SHA-256):

- 21 of the 22 files are the same.
- `pc/hd10.img` (10 653 696 bytes, dated 2026-07-04) is **only in RetroFS**, and it is not even committed there (it
  shows as untracked in `git status`). Deleting the RetroFS folder would lose it.

### Text only (not a dependency)

- Descriptions in RetroIO project files (`RetroIO.Management.Client`, `.Management.Contracts`, `.Server`,
  `.Protocols.Xmsg.Ndfs`, `.Protocols.Xmsg.Servers`) still say "RetroFS"; `RetroIO.Storage.Local.Tests.csproj` still
  has `RetroFS` as author, company and copyright.
- `RCL/RetroXmsg/src/RetroXmsg.Hub/RetroXmsg.Hub.csproj`: a comment.
- RetroIO's Econet tests use a disc named "RetroFS" as test data; a RetroServer test has a RetroFS header comment.
- Documents and hand-offs that mention the RetroFS path: under `Ronny/` (TODO notes, a NDFS hand-off, RetroHub's
  plans), under `RCL/Migration/recovery-2026-12-12-NDInsight/`, and RetroCore notes under `Repos/Ronny/RetroCore`.
- Claude settings files (`.claude/settings.local.json`) in several folders.

## 5. What RetroFS has that RetroIO does not

- **Projects:** RetroFS has 34 project files today, and all 34 are in the rename map. 32 moved (to RetroIO,
  RetroServer or RetroCommander). Two were left on purpose, with the map's reasons:
  - `RetroCommander/RetroCommander/RetroCommander.csproj`: "Program.cs is Console.WriteLine("Hello, World!") only."
  - `tools/NdfsBlock0Analyzer`: "References RetroCore Emulated.{HW,Lib,Machines} by relative path; moving it would
    recreate a cross-repo path reference."
- **Code after the import:** RetroFS has two commits after the commit the import was taken from (933d07b), both
  from 2026-10-20:
  - 965dd50 "NDFS: images and page allocation follow real SINTRAN M; disk types; quota charges index blocks" is in
    RetroIO as 953f653c, the same size (14 files, 1579 lines added, 192 removed).
  - f5ebdb4 "NDFS: Unreserved Pages is the quota pool, not a free page count" is in RetroIO as aa7a1cb8 (107
    added, 20 removed, against 111 and 21). 75 of its 78 added lines are the same; the other three are the same
    logic written as `if (!_userFile.UpdateUserQuota(...))` in RetroIO.
  - Both RetroIO commits are on RetroIO's main branch. That they behave the same was checked by reading, not by
    running tests.
- **Uncommitted in RetroFS:** only `demo/test-images/pc/hd10.img` (see section 4).
- **Removed from RetroIO on purpose:** the old storage layer (`RetroVFS`, `VfsCore`, `MountRegistry`,
  `IVolumeProvider` and every volume provider), commit af1e65fd on 2026-11-29. RetroFS still has it, and RetroHub is
  built on it.

## Options

1. **Retire RetroFS; keep RetroHub as a dormant archive.** Leave the RetroHub repositories as they are on Azure, not
   building. First copy `pc/hd10.img` somewhere kept (for example RetroIO's test images, if it is wanted), and
   accept that the migration tools can no longer be run again. Cheapest; RetroHub can be ported later from its
   history.
2. **Keep RetroFS, frozen, only so RetroHub has something to build against.** It does not build today anyway: the
   uncommitted RetroHub work needs either finishing against RetroFS or setting aside first. Costs keeping a second
   copy of the storage code that RetroIO has moved on from.
3. **Move RetroHub onto RetroIO.** Rename the 20 types (mechanical), then rewrite `UserVfsService` and
   `FileOperationService` around RetroIO's file sources, since the per-user `RetroVFS` and the volume providers no
   longer exist. Before that, Ronny decides what happens to the uncommitted RetroHub work (16 new files, 9 changed).
   The two mount types that had no provider (Azure blob, NDFS over the network) need a decision too: RetroIO has an
   Azure blob file source but no NDFS network one.

In all three: the RetroFS Azure repository keeps the full history, and the text-only mentions in RetroIO project
descriptions can be updated whenever convenient.
