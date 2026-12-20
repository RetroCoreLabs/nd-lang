# Moving RetroHub from RetroFS to RetroIO: analysis and plan (2026-12-20)

Question from Ronny: can RetroHub (the web app for browsing and running C64, Dragon and CoCo disk images in a
browser, with Azure user accounts) be moved off RetroFS onto RetroIO so that it compiles and works, and how?

Folders are named from the development folder on Ronny's machine (`Ronny/RetroHub-Backend`, `RCL/RetroIO`, ...).
Every fact below was read in the code, or measured by a build or test run, on 2026-12-20, unless it is marked
NOT VALIDATED. Estimates are marked ESTIMATE. Nothing was committed or changed in any repository.

Builds on `docs/retrofs-retirement-analysis-2026-12-19.md`. Two of its statements were wrong and are corrected in
section 1.3.

## Short answer

- **Yes, it can be done, and it was proved.** A throwaway copy of the backend (with Ronny's uncommitted June work
  in it) was moved onto RetroIO in a temporary folder outside every repository: it built with **0 errors** and
  **13 of 13 tests passed**, including two new ones that mount a real C64 `.d64` image through the new code and
  list its 16 files, and write then read a file in a mounted folder. The copy was deleted afterwards.
- **What it takes:**
  1. RetroHub must move from .NET 9 to **.NET 10**: every RetroIO package is built for `net10.0` only.
  2. Six RetroFS project references become six RetroIO **NuGet packages from the local feed** (`RCL/localfeed`),
     the same way RetroServer and RetroCommander take RetroIO.
  3. Most of RetroHub only needs new `using` lines. Two files need a rewrite: `UserVfsService` (the per-user
     mount table) and `FileOperationService` (file reads and writes). About 300 lines, done in the trial.
  4. The **"Acorn user name"** feature in the June work cannot work as written: RetroFS removed it on 2026-06-28
     and RetroIO never had it. Ronny has to decide what happens to it (question 1). The two compile errors seen
     today are exactly this.
  5. Two mount types, **Azure blob** and **NDFS over the network**, had no working provider in RetroFS either.
     They now fail with a clear "not supported" error. Whether to wire them up is a question (question 3).
- **The frontend needs one small change at most** (the Acorn user name fields), and otherwise none: it talks to
  the backend over HTTP and the routes and JSON shapes stay the same.

## 1. Every RetroFS API RetroHub uses, and its RetroIO replacement

Method: every `using RetroFS...` line and every fully-qualified `RetroFS.` name in `RetroHub.Api` and its tests
was listed, then every use of the imported types was read in the files below. The RetroIO side was read in
`RCL/RetroIO/src` (HEAD 6f6ae99c, 2026-12-19) and then proved by the trial build against the local-feed packages
dated 2026-12-13.

### 1.1 Rename only (change the `using` line and the package; the code stays)

| RetroHub file:line | RetroFS name | RetroIO name | Package |
|---|---|---|---|
| `RetroHub.Api/Controllers/UsersController.cs:3`; uses `RetroUser` at 30, 34, 59, 93 | `RetroFS.RetroIDP` (`RetroUser`) | `RetroIO.Identity` | RetroIO.Identity |
| `RetroHub.Api/Services/Auth0RetroIdpBridge.cs:3`; `IRetroIDP` at 13, 18; calls `LoadAsync` 39, `AuthenticateViaExternalIdentityAsync` 61, `UpdateUserAsync` 98/132, `SaveAsync` 101/123/135, `GetUserAsync` 108, `ListUsersAsync` 114, `SetPasswordAsync` 120 | `RetroFS.RetroIDP` (`IRetroIDP`, `RetroUser`) | `RetroIO.Identity` | RetroIO.Identity |
| `RetroHub.Api/Services/Auth0RetroIdpBridge.cs:2`; `EconetUserProfile.ApplyDefaults` 94/199, `FromRetroUser` 143, `EconetMetadataKeys.BootOpt/HomeDisc/DiscMask/Home/Lib/AllowEmptyPassword` 171-196 | `RetroFS.Protocols.Econet.FileServer.Users` | `RetroIO.Protocols.Econet.FileServer.Users` | RetroIO.Protocols.Econet |
| `RetroHub.Api/Program.cs:125, 140` | `RetroFS.RetroIDP.IRetroIDP`, `RetroFS.RetroIDP.JsonRetroIDP` | `RetroIO.Identity.IRetroIDP`, `RetroIO.Identity.JsonRetroIDP` | RetroIO.Identity |
| `tests/RetroHub.Api.Tests/Auth0RetroIdpBridgeTests.cs:3`; `JsonRetroIDP` 12/21, `GetUserByExternalIdentityAsync` 49 | `RetroFS.RetroIDP` | `RetroIO.Identity` | RetroIO.Identity |
| `RetroHub.Api/Services/UserVfsService.cs:343-354` (`DriverFactory`, `Register`, `Detect`, `FileSystemType`) | `RetroFS.Local` | `RetroIO.Storage.Local` | RetroIO.Storage.Local |
| `UserVfsService.cs:346-353`: `CommodoreDiskDriverProvider`, `T64DriverProvider`, `PcFloppyDriverProvider`, `DragonVdkDriverProvider`, `DragonDskDriverProvider`, `V7DriverProvider`, `FfsDriverProvider` | `RetroFS.Local.Drivers` | `RetroIO.Storage.Local.Drivers` | RetroIO.Storage.Local |
| `UserVfsService.cs:351` `NdfsDriverProvider` | `RetroFS.NDFS.Drivers` | `RetroIO.Storage.Ndfs.Drivers` | RetroIO.Storage.Ndfs |
| `UserVfsService.cs:270-286` `PartitionDetectionService.DetectPartitions`, `PartitionInfo` (`Id`, `DisplayText`, `SizeSectors`, `IsBootable`, `TableType`) | `RetroFS.Local.Partitions` | `RetroIO.Storage.Local.Partitions` | RetroIO.Storage.Local |

All member calls in this table compiled unchanged in the trial. One small catch: RetroIO's
`RetroIO.Storage.Local.Partitions.PartitionInfo` has the same short name as RetroHub's own
`RetroHub.Api.Models.PartitionInfo`, so `UserVfsService` has to write one of them out in full (compile error
CS0104 in the first trial build, fixed by naming it in full).

`V7DriverProvider` was missing from yesterday's list of 26 types; it is used at `UserVfsService.cs:352` and is in
RetroIO (`RetroIO.Storage.Local/src/Drivers/BsdDriverProvider.cs:33`).

### 1.2 Redesign (the type is gone from RetroIO)

| RetroHub file:line | RetroFS API | What it did | RetroIO replacement |
|---|---|---|---|
| `UserVfsService.cs:22, 34, 40-74, 220-229` | `RetroVFS` (one per user), `new RetroVFS(enablePersistence: false)` | per-user table of mounted volumes | a per-user dictionary `volume id -> IFileSource` kept by RetroHub itself (section 2) |
| `UserVfsService.cs:96, 400` | `RetroVFS.Mount(type, uri, volumeId, readOnly)` | open a volume from a type string and a URI | `IFileSourceKind.OpenAsync(options)` with option ids instead of a URI |
| `UserVfsService.cs:161` | `RetroVFS.Unmount(volumeId)` | close a volume | `IFileSource.Dispose()` and remove it from the dictionary |
| `UserVfsService.cs:79, 132`; `UserVfsController.cs:164-177` | `MountInfo` (returned by the mount call) | returned to the browser as the mount result | return RetroHub's own `UserMountInfo` (the frontend already expects that type: `RetroHub-Frontend/src/services/vfsApi.ts:56-57`) |
| `UserVfsService.cs:357-373` | `NativeVolumeProvider`, `DiskImageVolumeProvider(driverFactory)`, `TnfsVolumeProvider`, `EconetVolumeProvider`, `RetroVFS.RegisterProvider` | register the four mount types | `FileSourceKindRegistry` filled by `FileSourceKinds.AddTo` (local folder, FTP, FTPS, SFTP, TNFS, Econet, ZIP) plus `new DiskImageFileSourceKind(driverFactory)` |
| `FileOperationService.cs:24-33, 38, 57, 75, 95, 116, 136, 154, 197` | `RetroVFS.GetProvider(volumeId)` | find the volume | `UserVfsService.GetSourceAsync(userId, volumeId)` |
| `FileOperationService.cs:44, 63, 81, 101, 119, 139, 160, 203` | `new UrnContext { VolumeId = ... }` | context passed to every provider call | not needed: a file source is already one volume. (`UrnContext` still exists in `RetroIO.Storage.Core`, but nothing in the new code needs it.) |
| `FileOperationService.cs:49` | `provider.OpenReadAsync(context, path)` | read a file | `IFileSource.OpenReadAsync(path)` |
| `FileOperationService.cs:68` | `provider.ReadFile(context, path)` | read a file as bytes | `OpenReadAsync` and copy to a byte array |
| `FileOperationService.cs:87, 106` | `provider.WriteFile(context, path, data)` | write a file | `IFileSource.WriteAsync(path, stream)` |
| `FileOperationService.cs:122, 142` | `provider.GetMetadata(context, path)` | does the file exist | `IFileSource.GetEntryAsync(path)` (null = not there) |
| `FileOperationService.cs:165, 208` | `provider.ListDirectory(context, path)` -> entries with `.Name`, `.Metadata.IsDirectory/Size/ModifiedTime` | list a folder | `IFileSource.ListAsync(path)` -> `FileMetadata` with `Name`, `IsDirectory`, `Size`, `ModifiedTime` |
| `tests/RetroHub.Api.Tests/EconetVolumeProviderRegistrationTests.cs:1, 11` | `new EconetVolumeProvider()` | checks the Econet provider can be created | check that the registry has the `econet` kind |

Why these are gone: RetroIO commit af1e65fd (2026-11-29) removed RetroVFS, the mount registry and every volume
provider and replaced them with file sources (read in yesterday's analysis; not re-checked today).

The new file calls are all `async`, so in `RetroHub.Api/Controllers/FileOperationController.cs` two actions,
`CheckFileExists` (line 189) and `ListFiles` (line 225), change from `ActionResult` to `async Task<ActionResult>`.
The routes and the JSON they return stay the same.

### 1.3 Corrections to the 2026-12-19 analysis

- **The four "management" types are not RetroFS types.** `TnfsSettingsDto`, `UpdateTnfsSettingsRequest`,
  `EconetSettingsDto` and `UpdateEconetSettingsRequest` are RetroHub's own classes in
  `RetroHub.Api/Models/Management/ManagementModels.cs` (namespace `RetroHub.Api.Models.Management`, line 1). They
  only share names with RetroFS classes; yesterday's name match counted them by mistake. Nothing to migrate.
- `V7DriverProvider` was missing from the list (see 1.1).

### 1.4 What else talks to RetroFS without a code reference

`RetroHub.Api/Services/RetroFsManagementClient.cs` calls a running server over HTTP: `GET/PUT
/api/v1/settings/tnfs` and `/api/v1/settings/econet` (lines 36-45), at `RetroFS:ManagementApiUrl`, default
`http://localhost:5080` (`Program.cs` in the June diff, and `appsettings.json`). In RetroIO the same routes are
served by `RetroIO.Management.Api` (`Controllers/SettingsController.cs:70` for `tnfs`), which RetroServer hosts
(`RetroIO.Server/src/RetroServerComposition.cs:512` calls `AddRetroManagementApi`). RetroIO also ships a ready
client for those routes (`RetroIO.Management.Client/src/ManagementApiClient.cs:1621-1672`). Which port RetroServer
listens on, and whether its JSON shape still matches RetroHub's own DTOs, is NOT VALIDATED (no server was run).
The statistics and sessions routes in `ProtocolsController.cs:63, 82, 141, 160` were not checked against the
server either: NOT VALIDATED.

## 2. How file sources replace RetroHub's mount layer

### What RetroIO gives

- `IFileSource` (`RetroIO.Storage.Core/src/FileSources/IFileSource.cs:35`): one open thing with files in it, a disk
  image, a folder or a file server. Paths use `/`. Calls: `Describe`, `ListAsync`, `GetEntryAsync`,
  `GetPropertiesAsync`, `OpenReadAsync`, `WriteAsync`, `DeleteAsync`, `RenameAsync`, `CreateFolderAsync`,
  `DeleteFolderAsync`, `SetPropertiesAsync`. Disposing it closes the image or the connection.
- `IFileSourceKind` (`IFileSourceKind.cs:45`): one kind of source, with an `Id`, the list of settings it needs
  (`ConnectionOptions`) and `OpenAsync(settings)`.
- `FileSourceKindRegistry` (same file): a list of kinds, looked up by id.
- `FileSourceKinds.AddTo(registry)` (`RetroIO.Storage.Providers/src/FileSources/FileSourceKinds.cs`) adds: local
  folder, FTP, FTPS, SFTP, TNFS, Econet, ZIP.
- `DiskImageFileSourceKind(DriverFactory)` (`RetroIO.Storage.Local/src/DiskImageFileSource.cs:211`) opens a disk
  image with the drivers in the factory; it is not added by `AddTo`, the program adds it with its own driver list.

There is deliberately no per-user mount table in RetroIO any more. RetroHub keeps its own: that is the design.

### Design

`UserVfsService` keeps:

- one `FileSourceKindRegistry`, built once: `FileSourceKinds.AddTo` plus `DiskImageFileSourceKind` over the same
  eight drivers RetroHub registers today;
- per user, a dictionary `volume id -> IFileSource`;
- per user, one "restore" task that re-opens the user's saved mounts from Azure Table storage (or memory) the
  first time the user is seen. Unlike today, callers wait for it, so the first request after a restart no longer
  races the restore (today it is fired with `Task.Run` and not awaited, `UserVfsService.cs:70`).

A mount is: turn RetroHub's saved settings into the kind's option ids, call `OpenAsync`, put the source in the
user's dictionary, save the record as today. An unmount disposes the source and deletes the record. The saved
records keep their current shape, so existing mounts in Azure Table storage still load.

How RetroHub's settings map to the kinds (option ids read in `ConnectionSettings.cs:23-48`,
`DiskImageFileSource.cs:216-221`, `TnfsFileSourceKind.cs:27-46`, `EconetFileSourceKind.cs:25-64`,
`LocalFolderFileSourceKind.cs:21-35`; RetroHub keys read in `RetroHub-Frontend/src/components/files/MountProviderDialog.tsx:120-178`
and `UserVfsController.cs:62-96`):

| RetroHub mount type | RetroIO kind id | Settings passed |
|---|---|---|
| DiskImage | `diskimage` | `path` = imagePath, `partition` = partition, `read_only` |
| NativeDirectory | `local` | `path` = nativePath, `read_only` |
| TnfsNetwork | `tnfs` | `host`, `port`, `user` = username, `password`, `read_only` |
| EconetNetwork | `econet` | `host`, `port`, `user` = username, `password` |
| AzureBlob | none chosen | fails with "not supported" (question 3) |
| NdfsNetwork | none exists | fails with "not supported" (question 3) |

Partitions change form: RetroFS took a URI like `img:///path#partition` or `bsd:///path#a`, built in
`UserVfsController.cs:117-159`. RetroIO takes the partition as its own setting: empty or `raw` for the whole
image, a letter `a`-`h` for a BSD or Sun label, a number `0`-`3` for an MBR entry
(`DiskImageFileSource.cs:135-178`). So the URI building in the controller is no longer needed for opening; it can
stay only as the text saved in the audit log. Whether the partition ids RetroHub's analyse call shows to the user
(`PartitionInfo.Id`) are exactly the values `DiskImageFileSource` accepts for every table type is NOT VALIDATED.

### Code sketch (this is what built and passed in the trial)

```csharp
public class UserVfsService : IDisposable
{
    private readonly FileSourceKindRegistry _kinds = new();
    private readonly ConcurrentDictionary<string, ConcurrentDictionary<string, IFileSource>> _userSources = new();
    private readonly ConcurrentDictionary<string, Task> _userLoads = new();

    public UserVfsService(IUserMountRepository mounts, IAuditLogRepository audit, MountCredentialProtection protect)
    {
        ...
        FileSourceKinds.AddTo(_kinds);                              // local, ftp, ftps, sftp, tnfs, econet, zip
        _kinds.Add(new DiskImageFileSourceKind(CreateDriverFactory())); // the eight drivers RetroHub uses today
    }

    public async Task<IFileSource?> GetSourceAsync(string userId, string volumeId, CancellationToken ct = default)
    {
        var sources = await GetUserSourcesAsync(userId, ct);     // waits for the one-time restore
        return sources.TryGetValue(volumeId, out var s) ? s : null;
    }

    public async Task<UserMountInfo> MountProviderAsync(string userId, ProviderType type, string uri,
        string volumeId, string displayName, Dictionary<string, string> config, bool readOnly = false)
    {
        var sources = await GetUserSourcesAsync(userId, CancellationToken.None);
        IFileSource source = await OpenAsync(type, config, readOnly, CancellationToken.None);
        if (!sources.TryAdd(volumeId, source)) { source.Dispose(); throw new InvalidOperationException(...); }
        ... save the UserMountInfo record and the audit entry exactly as today ...
        return _credentialProtection.SanitizeMountForResponse(mount);
    }

    private Task<IFileSource> OpenAsync(ProviderType type, Dictionary<string, string> c, bool readOnly, CancellationToken ct)
    {
        var o = new Dictionary<string, string>();
        string kindId;
        switch (type)
        {
            case ProviderType.DiskImage:
                kindId = "diskimage";
                o[ConnectionSettings.PathId] = c.GetValueOrDefault("imagePath", "").Trim().Trim('"', '\'');
                o[DiskImageFileSourceKind.PartitionId] = c.GetValueOrDefault("partition", "").Trim();
                o[ConnectionSettings.ReadOnlyId] = readOnly ? "true" : "false";
                break;
            case ProviderType.NativeDirectory: kindId = "local"; ... break;
            case ProviderType.TnfsNetwork:     kindId = "tnfs";  ... host, port, user, password, read_only ... break;
            case ProviderType.EconetNetwork:   kindId = "econet"; ... host, port, user, password ... break;
            default: throw new NotSupportedException("No RetroIO file source kind for " + type + ".");
        }
        IFileSourceKind kind = _kinds.Find(kindId) ?? throw new InvalidOperationException(...);
        return kind.OpenAsync(o, ct);
    }
}

// FileOperationService: every call becomes "find the user's source, call it".
public async Task<byte[]> ReadFileAsBinaryAsync(string volumeId, string filePath)
{
    IFileSource source = await GetSourceAsync(volumeId);           // throws "Volume not mounted" when absent
    await using Stream s = await source.OpenReadAsync("/" + filePath.TrimStart('/'));
    using var copy = new MemoryStream();
    await s.CopyToAsync(copy);
    return copy.ToArray();
}
```

One behaviour change worth knowing: today a saved mount that fails to re-open is silently skipped
(`UserVfsService.cs:403-406`, `catch (Exception) { }`). The sketch writes it to the audit log instead.

## 3. How RetroHub should reference RetroIO

Read on disk:

- RetroIO is built for `net10.0` only (`RCL/RetroIO/src/eng/build/Directory.Build.props:4`), version `0.1.0`
  (`Directory.Version.props:3`). RetroHub is `net9.0` (`RetroHub.Api.csproj`, `tests/RetroHub.Api.Tests/RetroHub.Api.Tests.csproj:4`).
  A .NET 9 project cannot use .NET 10 packages, so **RetroHub must move to .NET 10.** The .NET 10 SDK (10.0.401) is
  installed. With no `global.json` in RetroHub, the trial build was run by the newest installed SDK, 11.0.101.
- RetroIO's packages are published to a **local folder feed**, `RCL/localfeed` (11 066 RetroIO package files; the
  newest storage packages are `0.1.0-local.20261213003744`, i.e. built 2026-12-13, six days older than RetroIO's
  HEAD). RetroIO's own `nuget.config` lists only nuget.org.
- Both apps that already use RetroIO take it this way: `RCL/RetroServer/src/nuget.config` and
  `RCL/RetroCommander/src/nuget.config` add `<add key="local" value="../../localfeed" />`, and
  `RCL/RetroServer/src/Directory.Packages.props` pins every RetroIO package as `0.1.0-local.*`, with a comment that
  this makes a fresh local publish always win.

**Recommendation: the same as RetroServer.** A `nuget.config` with nuget.org plus the local feed, and these six
package references at `0.1.0-local.*`, which is what the trial used:

```xml
<PackageReference Include="RetroIO.Storage.Core"      Version="0.1.0-local.*" />
<PackageReference Include="RetroIO.Storage.Local"     Version="0.1.0-local.*" />
<PackageReference Include="RetroIO.Storage.Ndfs"      Version="0.1.0-local.*" />
<PackageReference Include="RetroIO.Storage.Providers" Version="0.1.0-local.*" />
<PackageReference Include="RetroIO.Protocols.Econet"  Version="0.1.0-local.*" />
<PackageReference Include="RetroIO.Identity"          Version="0.1.0-local.*" />
```

`RetroIO.Storage.Providers` pulls in a lot with it (the trial resolved 26 RetroIO packages, among them XMSG, HDLC,
Ethernet and pcap ones, from `RetroHub.Api/obj/project.assets.json`). It builds, but the web app carries all of
that. Project references by path (as RetroHub did with RetroFS) would also work but tie RetroHub to a folder layout
and were not tried.

Two practical points: the local feed is a folder on Ronny's machine, so an Azure DevOps build pipeline for RetroHub
would not see it (NOT VALIDATED whether RetroHub has such a pipeline; none was looked for). And RetroHub's layout does
not follow the house rule "only README, LICENSE, .gitignore, .gitattributes and .github in the root, everything else
under `src/`": its `.sln` and projects sit in the root. Moving them is separate from this migration.

## 4. Why it does not compile today, and what the June work is

### The two compile errors

Measured on 2026-12-19 (yesterday's analysis): both in `RetroHub.Api/Services/Auth0RetroIdpBridge.cs`:

- line 150: `AcornUsername = profile.AcornUsername` - `EconetUserProfile` has no `AcornUsername`;
- line 166: `user.Metadata[EconetMetadataKeys.AcornUsername] = ...` - `EconetMetadataKeys` has no `AcornUsername`.

Cause, read in RetroFS commit 4a20d80 (2026-06-28, "Fix Econet *CAT* and align file server with PiFS protocol
analysis"): it removed `public const string AcornUsername = "econet.acornUsername";`, the profile property, and the
line that read it with `user.Username` as the fallback. RetroIO took the code after that commit: its
`EconetUserProfile.FromRetroUser` (`RetroIO.Protocols.Econet/src/FileServer/Users/EconetUserProfile.cs:85-105`)
sets `Username = user.Username` and has no separate Acorn name. So an Econet user now logs in with the RetroIDP
user name itself.

These two errors are the same on RetroFS and on RetroIO; moving to RetroIO does not fix them on its own. In the
trial they were bridged so the rest could be built: the profile sends `profile.Username` as `acornUsername`, and an
admin request that tries to set an Acorn name fails with "not supported". That is a placeholder for the trial, not
a proposal; what to really do is question 1.

### What the June uncommitted work is for

Read from `git status` and `git diff` in `Ronny/RetroHub-Backend` (9 changed files, 10 new files or folders; the
`.csproj` was saved 2026-06-30). Together it adds **user accounts with Econet settings, an admin page for the TNFS
and Econet servers, Econet mounts, and encrypted mount passwords**:

- **User accounts through RetroIDP.** `Services/Auth0RetroIdpBridge.cs` (new): when someone logs in with Auth0, it
  finds or creates a matching RetroIDP user (by the Auth0 "sub"), copies the e-mail and name, fills in Econet
  defaults, and offers list/get/update/set-password. `Program.cs` registers a `JsonRetroIDP` that keeps users in
  `users.json`/`groups.json` (default `Documents/RetroFS/idp`), configurable under `RetroIDP` in `appsettings.json`.
- **Admin user management.** `Controllers/UsersController.cs` (new, `api/admin/users`): list users, get one, and
  `PUT {id}/econet` to change a user's Econet settings (boot option, home disc, disc mask, home and library
  folders, allow empty password, and the Acorn name).
- **The user's own profile.** `Controllers/UserProfileController.cs` (new, `api/user/profile`): `GET econet` shows
  your Econet profile, `PUT econet/password` sets your Econet password. Models in `Models/EconetProfileModels.cs`.
- **Admin page for the file servers.** `Controllers/ProtocolsController.cs` (new, `api/admin/protocols`): get and
  change TNFS and Econet server settings, and show their statistics and sessions, by calling the RetroFS (now
  RetroServer) management API through `Services/RetroFsManagementClient.cs` and `Models/Management/ManagementModels.cs`.
- **Econet mounts.** `Models/ProviderType.cs` adds `EconetNetwork` (stored by name, not number, so old records are
  safe: `AzureTableUserMountRepository.cs:134, 150`, and JSON uses `JsonStringEnumConverter`, `Program.cs:49`).
  `Helpers/ProviderUriBuilder.cs` (new) builds `tnfs://`, `econet://`, `ndfs://` addresses from host and port in
  one place; `UserVfsService` registers the RetroFS Econet provider.
- **Mount passwords encrypted at rest.** `Services/MountCredentialProtection.cs` (new) encrypts password fields in
  saved mount settings with ASP.NET Data Protection and strips them from API answers; `UserVfsService` uses it on
  save, restore and list.
- **User id in one place.** `Helpers/UserClaimsHelper.cs` (new) replaces the controller's own claim lookup, which
  removes the old "dev-user-1" fallback (`UserVfsController.cs` diff).
- **File access per signed-in user.** `FileOperationService` now takes the user from the HTTP request
  (`IHttpContextAccessor`) instead of the earlier code.
- **Tests.** A new NUnit test project `tests/RetroHub.Api.Tests` (added to the `.sln`), with tests for the bridge,
  credential protection, the URI builder, the management client and the Econet provider. 11 tests; all 11 passed in
  the trial after the migration.

The frontend has matching uncommitted work (section 5).

## 5. The frontend

Found at `Ronny/RetroHub-Frontend` (a search of the development folder for `*RetroHub*` folders to depth 3 found
only `Ronny/RetroHub`, `Ronny/RetroHub-Backend` with its `RetroHub.Api` and tests, and `Ronny/RetroHub-Frontend`).
Last commit 37d34a2, 2025-12-02. It has **uncommitted work too**: 12 changed and 5 new files (`EconetProtocolPage.tsx`,
`TnfsProtocolPage.tsx`, `protocolsApi.ts`, a mount dialog test, `vitest.config.ts`), clearly the browser side of the
June backend work. It is Ronny's; nothing was touched.

It has no RetroFS code; it calls the backend over HTTP only. The routes it calls (read from `src/**/*.ts(x)`):
`/api/user/vfs/...`, `/api/files/{volumeId}/...`, `/api/admin/users...`, `/api/admin/protocols/...`,
`/api/user/profile/econet`, `/api/emulators...` and a few more. The migration keeps every route and every answer
shape, so **no change is needed for the migration itself.** Two points:

- **The Acorn user name.** The frontend shows and edits `acornUsername` in `src/services/userManagementApi.ts`
  (lines 18-309), `src/pages/UserManagement.tsx:151, 288, 470, 704-705`, `src/services/vfsApi.ts:33`, and uses it to
  pick the Econet login name in `src/components/files/MountProviderDialog.tsx:244`. What changes depends on question 1.
- **The mount answer.** The frontend expects `POST /api/user/vfs/mount` to return a `UserMountInfo`
  (`vfsApi.ts:56-57`), but the backend returned RetroFS's `MountInfo` (different fields). Returning RetroHub's own
  `UserMountInfo`, as the sketch does, makes the two agree. What the browser did with the old answer was not run
  and is NOT VALIDATED.

## 6. Plan, effort, risks

### Steps

All ESTIMATES of Claude working time, from the size of the trial; Ronny's testing is not counted.

| # | Step | What | Estimate |
|---|---|---|---|
| 0 | Keep Ronny's June work safe | Commit the June backend and frontend work as it is, on a branch, before any migration change, so the migration is a separate, readable change on top. Needs Ronny's yes (question 2). | 15 min |
| 1 | .NET 10 and packages | `net9.0` -> `net10.0` in both projects; ASP.NET packages from 9.0.9 to 10.x; `nuget.config` with the local feed; six RetroIO packages instead of six RetroFS project references; maybe `global.json`. | 30 min |
| 2 | Renames | The `using` changes in section 1.1 (5 files). | 15 min |
| 3 | Mount layer | `UserVfsService` and `FileOperationService` rewritten on file sources (section 2); two controller actions made `async`; mount returns `UserMountInfo`; the Econet registration test rewritten. | 2-3 h (done once in the trial) |
| 4 | Acorn user name | Whatever Ronny chooses in question 1, backend and frontend. | 30 min - 2 h |
| 5 | Tests | Keep the 11; add mount tests per type (disk image with and without partition, folder, TNFS and Econet against a local test server or RetroServer), a restore-after-restart test, and a file read/write test through the API. | 2-4 h |
| 6 | Run it | Start backend and frontend, sign in, mount a D64, a Dragon VDK and a CoCo DSK, open a file in the editor, start an emulator; check the admin protocol pages against a running RetroServer. | 1-2 h, needs Ronny's Auth0/Azure settings or the in-memory mode |
| 7 | Azure blob / NDFS mounts | Only if Ronny wants them (question 3). | 1-3 h each |

### Risks

- **Econet mounts become read-only.** RetroIO's Econet kind says: "Files can be listed and read, not yet saved"
  (`EconetFileSourceKind.cs:73`). Whether RetroFS's `EconetVolumeProvider` could save was not checked: NOT VALIDATED.
  Saving to an Econet mount from the editor may stop working.
- **Disk images open read-write by default** with `FileShare.Read` (`DiskImageFileSource.cs:102`): two users (or two
  mounts) of the same image file cannot both have it open for writing. RetroFS's rule was not compared: NOT VALIDATED.
- **Partition ids** shown by the analyse call may not all be accepted by RetroIO's partition setting (section 2).
- **Stale local feed.** The packages are six days behind RetroIO's HEAD. A fresh publish of RetroIO to the feed is
  needed before real work, and whatever changed in those six days was not built against.
- **Heavy dependency.** `RetroIO.Storage.Providers` brings 20 more RetroIO packages into the web app.
- **The management API port and JSON shape** against RetroServer are unchecked (section 1.4).
- **Two people's uncommitted work.** Both RetroHub checkouts carry months-old uncommitted work. Any migration done in
  place mixes with it unless step 0 is done first.
- **Security warnings.** The test project restore reported known-vulnerable `System.Security.Cryptography.Pkcs` and
  `.Xml` 9.0.9 (NU1902/NU1903). Moving the ASP.NET packages to 10.x should clear them: NOT VALIDATED.

### What the trial proved and did not prove

Proved (2026-12-20, in a copy under the session's temporary folder, deleted afterwards; the real checkout still
shows the same 19 `git status` lines as before): with the changes above, the backend and its tests build with 0
errors on .NET 10 against the local-feed RetroIO packages, all 11 existing tests pass, a `.d64` mounted through the
new `UserVfsService` lists 16 entries (first `BEVER <1001>`) and unmounts, and a folder mount writes and reads back a
file. Not proved: running the web app, TNFS or Econet mounts against a real server, Azure storage, the frontend,
the admin protocol pages.

## Questions for Ronny

1. **The Econet "Acorn user name".** The June work lets an admin give each user a separate Acorn login name (the
   name typed at `*I AM` on a BBC Micro). RetroFS dropped that on 2026-06-28 and RetroIO does not have it: an Econet
   user logs in with the RetroIDP user name. Options:
   - **(Recommended) Drop the separate name.** The backend shows the RetroIDP user name in its place; the admin field
     goes from the frontend. Matches RetroIO and the PiFS-aligned server; least code. Cost: users whose web name is
     not a valid Acorn name (too long, odd characters) cannot log in on Econet unless renamed.
   - **Put the separate name back into RetroIO** (metadata key, profile property, and the file server's login lookup).
     Keeps the June design. Cost: a change in RetroIO, and it reverses a decision made in the 4a20d80 commit for the
     file server.
   - **Keep it only inside RetroHub** as display text that the Econet server never uses. Cost: a field that looks
     like it does something and does not; not recommended.
2. **Commit the June work first?** Both RetroHub checkouts hold uncommitted work from about June 2026. Options:
   - **(Recommended) Claude commits it as it is, on a new branch in each repository, before the migration** - so
     nothing can be lost and the migration is a separate change. Cost: a commit of code that does not compile on its
     own (the two Acorn errors).
   - **Ronny commits or sorts it himself first.**
   - **Do the migration on top of the uncommitted work, all in one change.** Cost: the June work and the migration
     cannot be told apart later.
3. **Azure blob and NDFS-over-network mounts.** Neither had a working provider in RetroFS either. Options:
   - **(Recommended) Leave them failing with a clear "not supported" message, and hide them in the mount dialog.**
   - **Wire Azure blob to RetroIO's `AzureBlobFileSourceKind`** (RetroIO.Storage.Azure; marked as meant for servers).
   - **Build an NDFS network kind** - none exists in RetroIO; a larger piece of work.
4. **Is RetroHub still wanted at all?** It has been quiet since December 2025 and RetroFS is being retired. Options:
   - **(Recommended) Migrate it** with the plan above (about one working day of Claude time plus Ronny's testing).
   - **Park it**: keep the repositories as they are and accept that RetroHub stops building once the RetroFS folder
     is gone.
5. **How RetroHub takes RetroIO.** Options:
   - **(Recommended) Packages from the local feed, `0.1.0-local.*`**, like RetroServer and RetroCommander.
   - **Project references by path into the RetroIO checkout**, like it did with RetroFS. Cost: depends on folder layout.
6. **Move RetroHub to the house layout** (everything under `src/`, nothing in the root but the five GitHub items)
   while doing this, or leave that for later? Recommended: later, as its own change.
