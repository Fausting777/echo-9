from pathlib import Path
import unreal as u
root = Path(__file__).resolve().parents[2]
src = root / "art" / "fbx"
dst = "/Game/Echo9/Meshes"
u.EditorAssetLibrary.make_directory(dst)
assets = []
for name in ("SM_CorridorBay", "SM_SentinelDrone", "SM_EmergencyCell"):
    path = src / (name + ".fbx")
    if not path.is_file():
        raise RuntimeError(f"Missing original Blender export: {path}")
    if u.EditorAssetLibrary.does_asset_exist(f"{dst}/{name}"):
        assets.append(u.load_asset(f"{dst}/{name}"))
        continue
    options = u.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("original_import_type", u.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", False)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", True)
    task = u.AssetImportTask()
    for key, value in {
        "filename": str(path), "destination_path": dst, "destination_name": name,
        "automated": True, "replace_existing": False, "save": True, "options": options
    }.items():
        task.set_editor_property(key, value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj = u.load_asset(f"{dst}/{name}")
    if not isinstance(obj, u.StaticMesh):
        raise RuntimeError(f"Static mesh not imported: {dst}/{name}")
    assets.append(obj)
for asset in assets:
    u.log(f"ECHO9_ASSET_OK {asset.get_path_name()} vertices={asset.get_num_vertices(0)}")
map_path = "/Game/Echo9/ServiceDeck"
if not u.EditorAssetLibrary.does_asset_exist(map_path):
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    if not levels.new_level(map_path):
        raise RuntimeError(f"Could not create {map_path}")
    levels.save_current_level()
if not u.EditorAssetLibrary.does_asset_exist(map_path):
    raise RuntimeError(f"Missing saved level {map_path}")
u.log("ECHO9_IMPORT_COMPLETE")