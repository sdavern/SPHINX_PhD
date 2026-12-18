import unreal

folder_path = "/Game/Resources/Test/"  
blueprint_name = "MyNewActorBlueprint"
component_class_path = "/Script/SPHINX_Dev.GameItem"  

unreal.EditorAssetLibrary.make_directory(folder_path)

blueprint_factory = unreal.BlueprintFactory()
blueprint_factory.set_editor_property("ParentClass", unreal.Actor)

blueprint_asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    blueprint_name, 
    folder_path, 
    None, 
    blueprint_factory
)

component_class = unreal.SystemLibrary.find_class(None, component_class_path)

if not component_class:
    print(f"Component class {component_class_path} not found.")
else:
    blueprint_editor = unreal.AssetEditorSubsystem().open_editor_for_assets([blueprint_asset])

    scs = blueprint_asset.simple_construction_script

    new_node = scs.create_node(component_class, component_class_path.split('.')[-1])

    scs.add_node(new_node)

    blueprint_asset.mark_package_dirty()
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint_asset)

    print(f"Blueprint {blueprint_name} with component {component_class_path.split('.')[-1]} created successfully in {folder_path}")