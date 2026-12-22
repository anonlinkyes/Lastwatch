"""Author the two morning materials in a single headless UE editor run.
Use -AllowCommandletRendering -RenderOffScreen. Each script refuses to
overwrite an existing graph, so only run for an initial content bake.
"""
import os
import runpy
import unreal as ue

for script in ("BuildCanopy.py", "BuildPowder.py"):
    runpy.run_path(os.path.join(os.path.dirname(__file__), script))
ue.log("CANOPY AND POWDER READY")
