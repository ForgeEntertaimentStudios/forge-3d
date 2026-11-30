"""Forge 3D build profile.

Per-engine build options for this fork. The engine is a 3D animation tool for
mobile, not a general game engine, so the feature set is trimmed with the
standard SCons options instead of deleting engine code.

Modules are disabled with `module_<name>_enabled=no`; engine subsystems with the
matching `disable_*` option. Keep this file as the single place that documents
what Forge 3D builds with, and pass it to scons via FORGE_PROFILE=1 (default).
"""

# Modules kept out of the build. Each entry is a SCons `module_<name>_enabled=no`.
DISABLED_MODULES = [
	# 1. Multiplayer and XR (not used by an animation tool).
	"enet",
	"websocket",
	"webrtc",
	"upnp",
	"openxr",
	"webxr",
	"mono",  # C#
	# 2. Navigation, GridMap, TileMap, CSG, camera, Theora, lightmapper.
	"navigation_2d",
	"navigation_3d",
	"gridmap",
	"csg",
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
