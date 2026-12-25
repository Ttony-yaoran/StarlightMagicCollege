# Starlight Magic College

**Windows playable preview · v0.14.2 (Toby07).**

Starlight Magic College is an original first-person fantasy academy exploration project built with Unreal Engine 5.9. Walk through a star-lit campus, explore the main college and four distinct schools, discover interactive classrooms and observatories, and meet professors and magical familiars.

This is an early playable preview, not a finished commercial game. Character art, lighting, environment polish, performance on other PCs, and the full story remain in development. The separately sculpted newer character head studies are not part of this build. The in-game UI and dialogue are currently primarily Chinese; the instructions below and the player guide are English.

## Download and play (Windows)

No Unreal Editor or compiler is required to play.

1. Open the [v0.14.2 Toby07 release](https://github.com/Ttony-yaoran/StarlightMagicCollege-Playable/releases/tag/v0.14.2-toby07).
2. Download **all three** numbered archive parts (`.zip.001`, `.zip.002`, `.zip.003`).
3. Place them in the same folder. Open the first part with [7-Zip](https://www.7-zip.org/) and extract the entire archive. Alternatively, let the supplied PowerShell installer download, validate and extract everything.
4. Open the extracted `Windows` folder and run **Starlight.exe**. Keep the complete directory intact.

The game requires 64-bit Windows with a DirectX 12 / Shader Model 6 capable GPU and up-to-date graphics drivers. It was tested on a Windows 11 PC with an RTX 5080, not benchmarked on lower-end machines. Allow approximately 9 GB of free disk space if using the installer (download, combined archive, extracted game). If Windows reports a missing Visual C++ runtime, install the official Microsoft x64 redistributable.

### Codex quick start

Clone this public repository in a fresh folder and run the installer. This will install the already-built playable preview without downloading Unreal Engine. The script validates the SHA-256 of each archive part before extraction.

```powershell
git clone https://github.com/Ttony-yaoran/StarlightMagicCollege.git
cd StarlightMagicCollege
powershell -NoProfile -File .\scripts\Install-Playable.ps1
```

Open `Game\Windows\Starlight.exe` afterwards. If your machine prevents running local scripts, review the script first and use the manual 7-Zip instructions above rather than changing your device's security settings.

**Prompt to paste into Codex:**

> Clone https://github.com/Ttony-yaoran/StarlightMagicCollege into a new local folder, read README.md and docs/PLAYER_GUIDE.md, use scripts/Install-Playable.ps1 to download and verify the Windows preview, and show me how to launch Game/Windows/Starlight.exe. Do not modify my other projects or purchase anything.

## Controls

| Key | Action |
| --- | --- |
| W, A, S, D | Walk |
| Mouse | Look around |
| Shift | Run |
| E | Interact with doors, notes, professors, familiars and devices |
| Right mouse button | Focus / inspect |
| N | Switch day and night |
| M | Map / atlas |
| J | Seal collection book |
| H | Guide / notes |
| R | Return / reset |
| 1, 2, 3 | Duty lamps |
| P | Private discussion (where available) |
| F / G | Move up / down on the lift |
| F2 | Hide interface |
| F6 | Cycle frame-rate cap |
| F9 | Screenshot |
| Esc | Close an interaction or open options |

Read the [English player guide and walkthrough](docs/PLAYER_GUIDE.md) for the starting route, college entrances, exploration tips, and troubleshooting.

## Source and development

The [UE 5.9 C++ runtime source snapshot](SourceSnapshot/Starlight/) contains the original game-side source and sanitized project configuration corresponding to the playable revision. It is provided under the MIT license. The cooked Windows distribution contains the assets needed to play. The full uncooked editor content, private concept images, experimental character models, and local development caches are intentionally not included in this repository. Consequently, the source snapshot alone is **not** a complete reproducible editor project; use the release to play. See [source and third-party notices](docs/SOURCE_AND_LICENSES.md).

## Preview status

The retained developer build passed its automated 30-checkpoint route, including approaching and interacting with the Ember college professor. This is a technical playability check, not a claim of final art approval, compatibility with every PC, or commercial readiness.

## Contributing and verification

This is the main public source and maintenance repository. The [playable release repository](https://github.com/Ttony-yaoran/StarlightMagicCollege-Playable) hosts the existing Windows preview. The project is newly open-sourced; its community and contributor base are still developing.

Contributions to the open game-side C++ code, release verification, installation, documentation and accessibility are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) and [SECURITY.md](SECURITY.md). Python 3.10+ is sufficient to run the standalone release verification tests (no Unreal Editor required):

```powershell
python -m unittest discover -s tests -v
python scripts/verify_preview.py SHA256SUMS.txt Downloads
```

The second command checks the three archive parts after downloading them. After extraction, `python scripts/verify_preview.py BUILD_SHA256SUMS.txt Game` verifies the published build manifest. These checks do not build or render the game. A complete source-build workflow is a future goal, subject to asset redistribution rights.

## License

Original game-side code and installer: [MIT](LICENSE). Packaged game assets and engine components have separate notices; the MIT license does not relicense Epic or any third-party content.
