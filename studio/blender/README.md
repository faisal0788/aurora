# Aurora Blender studio

The editable sources live in `work/blender-art/assets`. The compiler uses the procedural C++ models by default. A checked local `.aumesh` in `work/mesh-edits` takes precedence for its matching ID. Both paths feed the same packed GPU buffer, including the normal, material, edge wear, joint group and pivot for each vertex. The host game supplies visible actions, poses, team colors, positions and health.

## Edit a model

The current installation already has the project-local Blender 4.5.17 Python environment. Opening the scenes interactively requires a compatible Blender desktop application. Save a separate working copy before editing if you want to keep the initial scene.

1. Open `work/blender-art/assets/APOC.blend`, or use another ID from the register. Frame zero is the export pose. Frames 1 through 144 provide a camera turntable. The 67 personnel and animal studies also include keyed poses. The studio lights and floor stay in the scene.
2. Keep the Aurora attributes, vertex group controls and material IDs. You can change shape, wear masks and surface assignments. Move articulated objects with their pivots. Renaming a Blender material does not change its game pigment. Export requires triangular faces and valid joint and material IDs. Local rig keys illustrate movement. The live renderer evaluates its own animation code.
3. Save the updated scene under its original type name and run the following commands from the repository root. The first command replaces only the exported inputs named on the command line. It leaves the Blender sources in place.

```bash
studio/blender/run.sh export_set.py APOC --replace
python3 build.py
'./Play Aurora 3D.sh'
```

The studio checks the ID, slot, limits, normals, packed triangle areas, pivot fields and joint assignments before installing a new export. The original game files are never edited. Inspect the model in the field and in the selection panel. Use Ctrl+F7 for the same-frame original. New models and code changes need a build and a review before use in a release.

## Rebuild from a clean checkout

The game build itself does not require Blender. To create the original editable scenes in a fresh working directory, install `uv` and a C++17 compiler and run these commands. The package installation uses a private environment inside `work`. Generated scenes, preview images, credentials and build products stay out of Git.

```bash
studio/blender/run.sh bootstrap
studio/blender/run.sh compile
studio/blender/run.sh test_suite.py --library assets
studio/blender/run.sh test_edits.py
studio/blender/run.sh export_set.py --all
python3 build.py
```

Use `test_suite.py --extend-library assets` to verify existing files against the procedural source and create missing scenes. It intentionally reports differences after edits. The round-trip report is in `work/blender-art/qa/roundtrip-civil.tsv`. Re-run `compile` after changing the compiler, a model builder or the studio headers.

For a CPU render of one scene run `studio/blender/run.sh bridge.py render assets/APOC.blend qa/APOC-preview.png --width 1920`. Paths supplied to the studio scripts are relative to `work/blender-art`. The GPU check `tests/library.sh` draws each model through the actual selection viewport. Its contact sheets are in `work/library`.

## Scope

Models share construction techniques and some components. Eight game IDs use documented aliases. See `review/MODELS.md` for the full register and known gaps. The original game supplies the comparison views. The user's reference images and generated design studies helped guide the art. Many profiles were authored directly from the supplied material and native measurements. Separate AI images were not generated for every type.
