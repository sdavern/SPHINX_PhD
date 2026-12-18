import unreal
import pandas as pd

TYPE_MAPPING = {
    'bool': 'BoolProperty',
    'string': 'StringProperty',
    'int': 'IntProperty'
}

def open_file_dialog():
    dialog = unreal.SystemLibrary.get_editor_property('file_dialog')
    file_path = dialog.open_file_dialog(None, 'Select File', '', '', 'CSV Files (*.csv)|*.csv', 1)
    if file_path and len(file_path) > 0:
        return file_path[0]
    return ""

def process_file(file_path):

    df = pd.read_csv(file_path)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    for index, row in df.iterrows():
        item_name = row['name']
        item_description = row['description']
        
        original_item_blueprint_path = "/Game/BPsForWidgets/MyItem"
        destination_path = "/Game/Resources/Items/"
        new_blueprint_name = f"{item_name}_BP"

        original_blueprint = unreal.EditorAssetLibrary.load_asset(original_item_blueprint_path)

        duplicated_blueprint = asset_tools.duplicate_asset(new_blueprint_name, destination_path, original_blueprint)
        duplicated_blueprint_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_blueprint.get_path_name())
        duplicated_blueprint_instance = unreal.get_default_object(duplicated_blueprint_generated_class)

        duplicated_blueprint_instance.Name = item_name
        duplicated_blueprint_instance.Description = item_description

        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.Actor, unreal.Vector(0,0,0))
        item_component = unreal.GameplayStatics.add_actor_component(actor, unreal.GameItem, item_name)

        duplicated_blueprint_instance.AddInstanceComponent(item_component)
        
        for i in range(1, 6):
            prop_type = row.get(f'Property {i} Type')
            prop_name = row.get(f'Property {i} Name')
            prop_value = row.get(f'Property {i} Value')

            if pd.notna(prop_type) and pd.notna(prop_name) and pd.notna(prop_value):
                prop_enum = TYPE_MAPPING[prop_type]

                original_property_blueprint_path = "/Game/BPsForWidgets/MyItemProperty"
                new_property_blueprint_name = f"{item_name}_{prop_name}_BP"
                duplicated_property_blueprint = asset_tools.duplicate_asset(new_property_blueprint_name, destination_path, original_property_blueprint_path)
                duplicated_property_blueprint_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_property_blueprint.get_path_name())
                duplicated_property_blueprint_instance = unreal.get_default_object(duplicated_property_blueprint_generated_class)

                duplicated_property_blueprint_instance.Name = prop_name
                if prop_enum == 'BoolProperty':
                    duplicated_property_blueprint_instance.Value = prop_value.lower() == 'true'
                elif prop_enum == 'IntProperty':
                    duplicated_property_blueprint_instance.Value = int(prop_value)
                else:
                    duplicated_property_blueprint_instance.Value = prop_value

                duplicated_blueprint_instance.Properties.append(duplicated_property_blueprint_instance)
 
        unreal.EditorAssetLibrary.save_asset(duplicated_blueprint.get_path_name())
