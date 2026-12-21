# Design a model for Tideline

[Download all 532 Blender scenes](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Preview-Blender-Scenes.zip) · [Browse the model index](https://github.com/faisal0788/aurora/blob/main/studio/blender/models.csv) · [Submit a design](https://github.com/faisal0788/aurora/issues/new?template=model-design.yml)

Use the [Tideline fleet roster](../../engine2/Fleet-roster.csv) to find the Studio ID for each playable unit or structure. The shared Blender archive comes from Meridian, but all new designs are for Tideline. You can edit and submit a design with Blender alone. The scenes were saved in Blender 4.5.17 LTS. The game and the build tools are optional for artists.

## Models and motion

The **assets** folder contains 532 editable base scenes. The included **models.csv** lists the models in the archive. Check **changes.csv** for the edits and triangle counts for each model. The online index follows the development branch.

The **actions** folder contains five separate Blender scenes with nine editable animations. Use those files for gesture curves and the files in **assets** for geometry. Each animation scene includes a reference body so you can see the pose. The reference bodies may differ from the current base meshes. See **actions/README.md** for instructions on exporting your edits.

## Start with a scene

1. Extract the ZIP. Search **models.csv** for a model ID. The index includes the category, scene filename, triangle count and any other IDs that share its design.
2. Open the corresponding file from **assets** in Blender. Try **GACNST.blend** for Azure Command, **AMCV.blend** for the Mobile HQ or **E1.blend** for the Rifleman.
3. Save a working copy. Use frame **0** for the export pose. Play frames **1–144** to see a camera turntable. Personnel and animal scenes also include pose studies. Blender animation is a preview. Aurora drives the motion in the game.
4. Edit the model objects in the model collection. The lights, floor and cameras are there to help you inspect your design. Preserve the original scale, axes, object pivots, mesh attributes and material IDs. Aurora uses those IDs for the in-game colors. Keep faces triangular and check moving parts at several points in the animation.

Use the base scenes in this release for geometry edits. Aurora adds lighting, faction colors, cargo and motion during play. Use the [offline comparison gallery](https://github.com/faisal0788/aurora/releases/download/v0.1.0-preview.15/Aurora-Unit-Gallery.html) to inspect 514 of the revised models by name or ID.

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

The exporter checks the model ID, slot, geometry, normals, material and joint assignments. A successful export produces **work/mesh-edits/GACNST.aumesh**. To update a previous export, add **--replace** to the last command. This replaces the named mesh input and keeps the Blender file. The check does not modify an installed game. To try your design, follow the [Tideline build instructions](../../engine2/README.md#build-from-this-directory) and configure CMake with `-DAURORA_OVERRIDES=/absolute/path/to/work/mesh-edits`.

## Rebuild the procedural library

The released scenes contain edits made after procedural generation. Use the ZIP above to work on the shipped designs. To study the original generator, run the following commands in a separate, clean source checkout.

~~~sh
studio/blender/run.sh bootstrap
studio/blender/run.sh compile
studio/blender/run.sh test_suite.py --library assets
studio/blender/run.sh test_edits.py
~~~

The studio scripts resolve scene paths relative to **work/blender-art**. The procedural generator refuses to overwrite existing scenes. Its comparison reports can differ from the hand-edited models in the release.
