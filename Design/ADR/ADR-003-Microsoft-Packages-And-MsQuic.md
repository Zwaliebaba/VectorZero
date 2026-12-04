# ADR-003 — Microsoft's NuGet packages, and MsQuic for UDP traffic

Status: accepted, 4 December 2026.

## Context

AGENTS.md R14 allowed the Windows SDK and the MSVC standard library and nothing else, with no package manager. On 4 December 2026 the owner decided two things: UDP traffic between client and server goes through MsQuic, taken from NuGet; and every package Microsoft publishes is allowed, naming C++/WinRT as another example.

## Decision

- **R14 is amended:** a package whose owner on nuget.org is Microsoft is allowed; anything else stays out. Allowed is not added: each package comes in by an ADR, at an exact version, in the `packages.config` of every project that compiles or links against it.
- **Restore is MSBuild's own.** Packages are restored into `packages\` at the root by `msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true`, which is what Visual Studio does on its own when it builds. CI runs it as a step of its own before the build, so that NuGet's notices about projects with nothing to restore are not made fatal by the build's `/warnaserror`. A project that imports a package fails with a message naming the restore command when the package is missing. `packages\` is never committed.
- **MsQuic** is `Microsoft.Native.Quic.MsQuic.Schannel`, version **2.6.4**: the Windows build, with TLS from the operating system's Schannel. It ships `msquic.lib` and `msquic.dll` for x64 and ARM64, and its MSBuild targets add the include path, link the import library and copy `msquic.dll` beside the binary.
- **Where it is used.** The transport is in `NeuronCore`, because both the client and the server speak it (ADR-001). `NeuronCore::QuicApi` owns the MsQuic function table for the process. `NeuronCore`, `NeuronCoreTests` and `VectorZero` import the package; any other project that comes to include `QuicApi.h`, or to link against code that calls it, imports it too.
- **Proved by a test.** `NeuronCoreTests` opens and closes the MsQuic table on the CI runner. It proves that the package restores, links, and puts its DLL beside the binary, and that the operating system accepts the API, before any game code depends on it.

## What it costs

- **Not raw UDP.** QUIC runs over UDP and adds what the game would otherwise write: connections, reliable and unreliable streams and datagrams, congestion control, and encryption. It also requires TLS: every server needs a certificate, which a development build can make for itself. That is a question for the task that first opens a connection.
- **A DLL beside the executable**, about 0.6 MB on each platform, which every way of shipping the game must carry.
- **An operating-system floor.** The Schannel build needs a Windows that supports TLS 1.3 for QUIC: Windows 11, or Windows Server 2022 and later. Windows 10 is out. Every machine that meets R16's instruction-set floor on ARM64 (Snapdragon X class) ships with Windows 11; an x64 Windows 10 machine that meets the AVX2 floor would still be refused. The alternative, the OpenSSL build of the same package, works on Windows 10 at the cost of a second TLS library in the process.
- **A restore step,** in CI and on a fresh clone.

## What it forecloses

- Writing the transport by hand on Winsock, and any non-Microsoft networking library.
- Windows 10, as above, unless the OpenSSL build replaces this one.
