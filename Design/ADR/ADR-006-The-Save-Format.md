# ADR-006 — The save format

Status: accepted, 4 December 2026. Written with stage 1 of the MVP plan (S1.7).

## Context

The MVP plan (3.7) asks for a versioned binary save that holds the whole state, written through a temporary file and a rename, with a loader that refuses a version it does not know and no migration. Stage 1 has a skeleton `Universe`, so this ADR fixes the mechanism and the format of what exists now, and says how what comes later joins it.

## Decision

**One function for both directions.** `NeuronCore::SaveArchive` is written and read by the same code. A saved type has one `Serialize(SaveArchive&)` member, which calls `Value()` on each of its fields in order. On an archive made by `ForWriting()` that appends them. On one made by `ForReading()` it reads them back into the same fields. Saving and loading cannot drift apart, because there is only one list.

**Encoding:**

- Every integer is little-endian at its declared width, whatever the machine.
- A `bool` is one byte, 0 or 1.
- An enumeration is its underlying type.
- A `double` is its IEEE-754 bits.
- A string is a 32-bit length and then its bytes.
- A count of items is 64 bits. A reader fails when the bytes left cannot hold that many items of a stated minimum size, so a damaged count never becomes a huge allocation.

**Failure is sticky.** A read past the end, a value a reader rejects, or a mismatch of an expected value fails the archive. Every later read leaves its field alone, and the caller discards the result.

**The file is `Run.sav`, version 1:**

| Field | Encoding |
|---|---|
| Magic number | the four bytes `VZSV` |
| Version | u32, 1 |
| The clock | i64 milliseconds since the run began |
| The delay scale | i32 hundredths |
| The generator | u64 state, u64 increment (odd) |
| The event queue | u64 next sequence number, u64 count, then per event: i64 time, u64 sequence, u8 kind, u32 subject, i64 value, in firing order |
| The pools | u64 count, then per pool: i64 amount in tenths, i64 rate in tenths a day, i64 time of its last event, u8 alarm, u8 empty, then each of its two predicted events as u8 present and, if present, i64 time and u64 sequence |

**The loader refuses:**

- another magic number or version;
- any byte left over;
- an event kind this build does not know, or a sequence number not yet given out;
- an event that does not fire strictly after the one before it, which also refuses the same event twice;
- an event before the clock, or for a pool that does not exist;
- a predicted event that is not in the queue with its kind and pool;
- a negative delay scale.

There is no migration: a new version starts a new run.

**Writing** goes to `Run.sav.tmp` beside the target, which is then renamed over it (`SaveArchive::WriteToFile`). A save interrupted half way leaves the previous one whole.

**The state's identity** is the FNV-1a hash of its save (`Universe::StateHash`). The catch-up test of ADR-005 compares states by it.

## How it is held

These were run and passed:

- `NeuronCoreTests` round-trips every encoding and checks its byte order. It checks the failures: past the end, a bad `bool`, an implausible count, a long string, a wrong expected value. It checks the published FNV-1a vectors, and a file written twice and read back.
- `GameLogicTests` holds the rest. A saved and loaded `Universe` writes the same bytes again. A save with a wrong magic number, another version, a missing last byte, an extra byte, or nothing at all is refused.

## What it costs

- **Every version change ends the runs in progress.** That is the MVP's rule (3.7), and it is cheap only while runs last a week.
- **The rename is not a flush.** The write reaches the operating system, not necessarily the disk. A power cut just after a save can lose it, though not the one before it.
- **A field added to any saved type** changes the format and bumps the version, even when the new field has an obvious default.

## What comes next

Later stages add to the end of this layout and bump the version each time they land:

- the world as it truly is (forces, settlements, sieges);
- each place's view;
- the clock anchor of the client's wall-clock seam;
- the run's marks (not counting, comparison arm).

The anchor is the client's and lives in `GameApp`, so in the one-process MVP it is saved beside the universe, in the same file.

## What it forecloses

- Text formats and general-purpose serialization libraries (R14).
- Loading a save from another version, or from a build that does not know one of its event kinds.
