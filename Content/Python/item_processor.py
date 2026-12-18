import unreal
import pandas as pd

TYPE_MAPPING = {
    'bool': 'BoolProperty',
    'string': 'StringProperty',
    'int': 'IntProperty'
}

def process_file(file_path):
    if not file_path:
        unreal.log_error("Invalid file path.")
        return
    
    try:
        df = pd.read_csv(file_path)
    except Exception as e:
        unreal.log_error(f"Failed to read CSV file: {e}")
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    for index, row in df.iterrows():
        item_name = row['Name']
        item_description = row['Description']

        original_item_blueprint_path = "/Game/BPsForWidgets/MyItem"
        destination_path = "/Game/Test/NewItems"
        new_blueprint_name = f"{item_name}"

        original_blueprint = unreal.EditorAssetLibrary.load_asset(original_item_blueprint_path)

        duplicated_blueprint = asset_tools.duplicate_asset(new_blueprint_name, destination_path, original_blueprint)
        duplicated_blueprint_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_blueprint.get_path_name())
        duplicated_blueprint_instance = unreal.get_default_object(duplicated_blueprint_generated_class)

        if not duplicated_blueprint_instance:
            unreal.log_error("Duplicated instance is not valid")
            continue

        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "Name", item_name)
        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "Description", item_description)

        tension_values = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
        unreal.log_warning(f"Tension list size: {len(tension_values)}")

        if pd.notna(row.get("Delightful")):
            tension_values[0] = float(row.get("Delightful"))

        if pd.notna(row.get("SociallyValent")):
            tension_values[1] = float(row.get("SociallyValent"))

        if pd.notna(row.get("Mysterious")):
            tension_values[2] = float(row.get("Mysterious"))

        if pd.notna(row.get("Thrilling")):
            tension_values[3] = float(row.get("Thrilling"))

        if pd.notna(row.get("Haunting")):
            tension_values[4] = float(row.get("Haunting"))

        if pd.notna(row.get("Morbid")):
            tension_values[5] = float(row.get("Morbid"))

        unreal.EditorAssetLibrary.set_editor_property(
            duplicated_blueprint_instance,
            "TensionArray",
            tension_values
        )


        original_actor_path = "/Game/BPsForWidgets/MyActor"
        actor_path = "/Game/Test/NewItemsBP"
        actor_name = f"{item_name}_BP"
        
        original_actor = unreal.EditorAssetLibrary.load_asset(original_actor_path)

        duplicated_actor = asset_tools.duplicate_asset(actor_name, actor_path, original_actor)
        duplicated_actor_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_actor.get_path_name())

        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "ItemPrefab", duplicated_actor_generated_class)

        properties_array = unreal.EditorAssetLibrary.get_editor_property(duplicated_blueprint_instance, "PropertiesBP")
        if properties_array is None:
            properties_array = []

 
        for i in range(1, 8):
            prop_type = row.get(f'Property {i} Type')
            prop_name = row.get(f'Property {i} Name')
            prop_value = row.get(f'Property {i} Value')

            if pd.notna(prop_type) and pd.notna(prop_name) and pd.notna(prop_value):
                prop_type = prop_type.strip() 
                prop_enum = TYPE_MAPPING.get(prop_type)

                if prop_enum is None:
                    unreal.log_error(f"Unknown property type: {prop_type}")
                    continue

                try:
                    original_property_blueprint_path = "/Game/BPsForWidgets/MyItemProperty"
                    itemprop_path = "/Game/Test/NewItemProps"
                    new_property_blueprint_name = f"{item_name}_{prop_name}_{prop_value}_BP"

                    original_property_blueprint = unreal.EditorAssetLibrary.load_asset(original_property_blueprint_path)

                    duplicated_property_blueprint = asset_tools.duplicate_asset(new_property_blueprint_name, itemprop_path, original_property_blueprint)
                    duplicated_property_blueprint_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_property_blueprint.get_path_name())
                    duplicated_property_blueprint_instance = unreal.get_default_object(duplicated_property_blueprint_generated_class)


                    unreal.EditorAssetLibrary.set_editor_property(duplicated_property_blueprint_instance, "Name", prop_name)
                    value = str(prop_value)

                    unreal.EditorAssetLibrary.set_editor_property(duplicated_property_blueprint_instance, "Value", value)

                    properties_array.append(duplicated_property_blueprint_generated_class)
                    
                except Exception as e:
                    unreal.log_error(f"Failed to duplicate or set property {prop_name} for item {item_name}: {e}")

        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "PropertiesBP", properties_array)
        

        unreal.EditorAssetLibrary.save_asset(duplicated_blueprint.get_path_name())
