# Design a model for Aurora

[Download all 532 Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.4/Aurora-Preview-Blender-Scenes.zip) · [Browse the model index](https://github.com/faisal0788/aurora/blob/main/studio/blender/models.csv) · [Submit a design](https://github.com/faisal0788/aurora/issues/new?template=model-design.yml)

You can edit and submit a design with Blender alone. The scenes were saved in Blender 4.5.17 LTS. The game and the build tools are optional for artists.

## Current source models

The ZIP contains all 532 editable scenes for Preview 4. The bundled models.csv lists the exact files in this release. The [online model index](https://github.com/faisal0788/aurora/blob/main/studio/blender/models.csv) follows the current branch. You can create editable Blender scenes from the current mesh archives on Linux with a source checkout and uv. Run the following commands in the repository root to get both redesigned buildings.

~~~sh
studio/blender/run.sh bootstrap
mkdir -p work/current-art
tar -xf packaging/geometry/meshlist03.tar.xz -C work/current-art GAWEAT.aumesh NAMISL.aumesh
for id in GAWEAT NAMISL
do
  studio/blender/run.sh bridge.py import "$PWD/work/current-art/$id.aumesh" "$PWD/work/current-art/$id.blend"
done
~~~

Open the .blend files in **work/current-art**. The Weather Control Device uses material 155 for polished silver. For another model, use its ID and locate the matching .aumesh in one of the five archives under **packaging/geometry**. Use a fresh output directory to preserve existing edits.

## Start with a scene

1. Extract the ZIP. Search **models.csv** for a model ID. The index includes the category, scene filename, triangle count and any other IDs that share its design.
2. Open the corresponding file from **assets** in Blender. Try **GACNST.blend** for an Allied construction yard, **AMCV.blend** for an Allied construction vehicle or **E1.blend** for a GI.
3. Save a working copy. Use frame **0** for the export pose. Play frames **1–144** to see a camera turntable. Personnel and animal scenes also include pose studies. Blender animation is a preview. Aurora drives the motion in the game.
4. Edit the model objects in the model collection. The lights, floor and cameras are there to help you inspect your design. Preserve the original scale, axes, object pivots, mesh attributes and material IDs. Aurora uses those IDs for the in-game colors. Keep faces triangular and check moving parts at several points in the animation.

Each released scene was opened and exported through the Aurora tools. All 532 outputs matched the mesh files shipped in Preview 4 byte for byte.

## Share a design

Open the [model design form](https://github.com/faisal0788/aurora/issues/new?template=model-design.yml). Include the model ID, a short explanation and a screenshot or render at gameplay scale. A second close-up helps reviewers see details. For a new concept, give it a proposed name and describe the model or role it would fit.

For finished work, attach a ZIP containing only the changed Blender scenes, or provide a public download link. Keep the original filename for replacements. Include the Blender version and any export or game tests you ran. Remove private paths, scripts, backup files and original game data before sharing. Submissions are public.

## Optional export check on Linux

Use a source checkout, a C++17 compiler and uv. Copy your edited file to **work/blender-art/assets** under the repository root. The following example checks GACNST. Replace that ID with your own.

~~~sh
studio/blender/run.sh bootstrap
studio/blender/run.sh compile
studio/blender/run.sh export_set.py GACNST
~~~

The exporter checks the model ID, slot, geometry, normals, material and joint assignments. A successful export produces **work/mesh-edits/GACNST.aumesh**. To update a previous export, add **--replace** to the last command. This replaces the named mesh input and keeps the Blender file. The check does not modify an installed game.

## Rebuild the procedural library

The released scenes contain edits made after procedural generation. Use the ZIP above to work on the shipped designs. To study the original generator, run the following commands in a separate, clean source checkout.

~~~sh
studio/blender/run.sh bootstrap
studio/blender/run.sh compile
studio/blender/run.sh test_suite.py --library assets
studio/blender/run.sh test_edits.py
~~~

The studio scripts resolve scene paths relative to **work/blender-art**. The procedural generator refuses to overwrite existing scenes. Its comparison reports can differ from the hand-edited models in the release.
