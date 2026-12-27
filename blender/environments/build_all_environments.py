"""
Forbidden Realms - build BOTH environment sets in one Blender run.
Version: ENV_SKIN 0.1.0 (Dec 27, 2026)
Author/vision: Alexander Lerbakken (Legendary Godking)
Coordinator/co-author: Clifford

Run on Randy (Blender 4.x), from this folder:
  blender --background --python build_all_environments.py -- ^
      --out export_out --render

Each set resets the scene, exports its own FBX pieces + .blend + log
under --out, and (with --render) an EEVEE preview PNG for Alexander's
0-10 score. Unrendered = below the 9/10 gate.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

try:
    import bpy  # noqa: F401
except ImportError:
    sys.exit("Run inside Blender: blender --background --python "
             "build_all_environments.py -- --out export_out --render")

import build_forsaken_province_l1 as forsaken  # noqa: E402
import build_world_hub as hub  # noqa: E402

if __name__ == "__main__":
    forsaken.main()
    hub.main()
    print("FR_ENV_LOG ALL ENVIRONMENTS DONE (forsaken + hub)")
