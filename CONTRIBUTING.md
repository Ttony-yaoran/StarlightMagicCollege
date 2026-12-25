# Contributing

Starlight Magic College is an early, independent fantasy exploration project. Contributions to the open source code, documentation, accessibility, installer and reproducible release checks are welcome.

## Get started

1. Read the [README](README.md), [player guide](docs/PLAYER_GUIDE.md) and [asset licensing notes](docs/SOURCE_AND_LICENSES.md).
2. Fork the repository and create a branch for one focused change.
3. For release tooling, use Python 3.10+ and run `python -m unittest discover -s tests -v`. To check the published preview files you already downloaded, run `python scripts/verify_preview.py SHA256SUMS.txt Downloads`.
4. For game-side code, explain the affected Unreal Engine version, class and behavior. The current snapshot lacks full editor assets; a full editor build is not currently reproducible from this repository. Do not claim a packaged test unless you actually performed it.
5. Open a pull request with a short description, testing performed and any limitations. Screenshots of the released game are helpful for visual issues; omit personal data.

## Scope and review

- Prefer small, explainable changes to the installer, verification tooling, documentation, gameplay logic and accessibility.
- Include steps to reproduce bugs, expected and actual results, OS and approximate GPU configuration if relevant.
- Do not commit engine source, marketplace assets, private references, credentials, user paths, cooked binaries or unlicensed material. Document provenance and license for any proposed new dependency.
- Contributions to the original code and documentation are accepted under the repository's MIT license. Third-party material retains its original terms.
- AI-assisted contributions are welcome when reviewed, tested and properly attributed where required. Do not submit generated output without checking its correctness and rights.

For a release, maintainers should verify the archive manifest, extracted build manifest and player instructions, then describe what was and was not tested.
