# Working with the Lastwatch repository

Use Git for Windows in a writable checkout. The first import includes the Unreal packages and music as ordinary Git files. You can launch and test without rebaking textures. The engine and compiler stay outside the repository.

## Before staging changes

Unreal can add an Android File Server security token to `Config/DefaultEngine.ini`. Git stores the filter name in `.gitattributes`, but each checkout needs its own filter commands. Run these once in PowerShell from the project root. They only affect this repository. Git for Windows supplies `sed` and `cat`.

```powershell
git config --local filter.lastwatchengine.clean 'sed -e "/^[[:space:]]*SecurityToken[[:space:]]*=/d"'
git config --local filter.lastwatchengine.smudge 'cat'
git config --local filter.lastwatchengine.required true
```

Review changes with `git status` and `git diff --cached --stat`. Before committing an engine config change, use this check. It only reports whether the staged file contains a token.

```powershell
git grep --cached -q -i -E '^[[:space:]]*SecurityToken[[:space:]]*=' -- Config/DefaultEngine.ini
if ($LASTEXITCODE -eq 0) { throw 'Stop. A security token is staged.' }
if ($LASTEXITCODE -ne 1) { throw 'Could not check the staged engine config.' }
```

If the check finds a token, configure the filter, run `git add --renormalize -- Config/DefaultEngine.ini` and repeat the check. Never paste a sign-in token or Steam join code into a commit or issue.

## Assets and local outputs

- Keep game-ready Unreal assets in `Content/Art` and the four score files in `Content/Music`. The [material notes](MorningMaterials.md) describe the generators. Texture packages can retain the import path on the originating PC. Regenerate from the scripts if you need to reimport a texture.
- Keep `Binaries`, `Builds`, `DerivedDataCache`, `Intermediate`, `Saved`, generated TGA masters, log files, local captures and signing material out of commits. Check the size of new binary assets before committing. Large media revisions add to the clone size.
- The [public playtest guide](Foundry31.txt) covers the separate 0.4.31 prerelease. See the [Foundry authoring notes](Foundry32.md) for working from this checkout and removing machine paths from regenerated art. Multiplayer participants need matching versions.
