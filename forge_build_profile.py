"""Forge 3D build profile.

The engine is a 3D animation tool for mobile, not a general game engine, so the
feature set is trimmed with the standard SCons options instead of deleting code
from the core (`core/`, `servers/`).

Modules are disabled with `module_<name>_enabled=no`, engine subsystems with the
matching `disable_*` option. This file is the single place that documents what
the fork builds with; the CI workflow reads it to build the same configuration.

Modules that other modules declare as optional dependencies (csg, gridmap,
websocket) stay enabled so glTF and GDScript keep working; the editor UI for
them is removed in Part 1.4 instead.
"""

# Modules kept out of the build. Each entry becomes `module_<name>_enabled=no`.
DISABLED_MODULES = [
	# 1. Multiplayer and XR (not used by an animation tool).
	"enet",
	"webrtc",
	"upnp",
	"openxr",
	"webxr",
	"mono",  # C#
	# 2. Navigation and the GridMap editor, camera, Theora, lightmapper.
	#    GridMap and CSG themselves stay enabled: glTF declares them as optional
	#    dependencies, and their glTF conversion code is guarded by
	#    MODULE_GRIDMAP_ENABLED / MODULE_CSG_ENABLED.
	"navigation_2d",
	"navigation_3d",
	"camera",
	"theora",
	"lightmapper_rd",
	# 3. 2D physics (ragdoll and cloth only need 3D physics).
	"godot_physics_2d",
]

# Engine subsystems kept out of the build (SCons `disable_*=yes`).
DISABLED_SUBSYSTEMS = [
	"physics_2d",
	"navigation_2d",
	"navigation_3d",
]


def get_scons_flags():
	flags = [f"module_{name}_enabled=no" for name in DISABLED_MODULES]
	flags += [f"disable_{name}=yes" for name in DISABLED_SUBSYSTEMS]
	return flags


if __name__ == "__main__":
	import sys
	print(" ".join(get_scons_flags()))
	sys.exit(0)
EOF
