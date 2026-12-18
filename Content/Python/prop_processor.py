import unreal
import pandas as pd

TYPE_MAPPING = {
    'bool': 'BoolProperty',
    'string': 'StringProperty',
    'int': 'IntProperty'
}

def process_props(file_path):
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
        prop_name = row['PropName']
        prop_value = row['PropValue']

        original_item_blueprint_path = "/Game/BPsForWidgets/MyItemProperty"
        destination_path = "/Game/Test/NewVectorProps"
        new_blueprint_name = f"{prop_name}_{prop_value}"

        original_blueprint = unreal.EditorAssetLibrary.load_asset(original_item_blueprint_path)

        duplicated_blueprint = asset_tools.duplicate_asset(new_blueprint_name, destination_path, original_blueprint)
        duplicated_blueprint_generated_class = unreal.EditorAssetLibrary.load_blueprint_class(duplicated_blueprint.get_path_name())
        duplicated_blueprint_instance = unreal.get_default_object(duplicated_blueprint_generated_class)

        if not duplicated_blueprint_instance:
            unreal.log_error("Duplicated instance is not valid")
            continue

        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "Name", prop_name)
        unreal.EditorAssetLibrary.set_editor_property(duplicated_blueprint_instance, "Value", prop_value)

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

        
