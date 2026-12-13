# Architecture rules

These rules keep Freesbee's parts independent, so each one can change without
breaking the others. Every contribution follows them; a change that needs to
break one starts as an issue that discusses the rule first.

- **Apps and the shell import `Freesbee.UI`, never Mahina directly.** The base can then change without rewriting apps. `Freesbee.UI` re-exports Mahina's QML types, so one import is enough.
- **Native apps live in this repository, one folder each under `apps/`.** Each app builds on its own, imports only `Freesbee.UI` (never `Freesbee.Shell` or another app), and talks to the shell through public interfaces (D-Bus, the control API). An app can then move to its own repository, with its history, once it needs its own release cycle or contributors, or is useful outside Freesbee. One repository can still produce one package per app.
- **Generic components go to [Mahina](https://github.com/ajunior/mahina).** Only what is specific to a desktop (bars, app grid, quick settings) or to FreeBSD (`bectl`, `pkg`, `sysrc`) lives in Freesbee.
- **English is the default language.** UI strings go through `qsTr()` so they can be translated.
