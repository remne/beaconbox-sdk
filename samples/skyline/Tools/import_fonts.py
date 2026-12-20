# Copyright Remne Technologies AB.
"""Imports the fonts of the HUD from Fonts/ into /Game/UI."""

import unreal

FOLDER = "/Game/UI"
tools = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.EditorAssetLibrary

for name, file in (("Display", "ChakraPetch-BoldItalic.ttf"), ("Label", "ChakraPetch-SemiBold.ttf")):
    task = unreal.AssetImportTask()
    task.filename = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Fonts/" + file
    task.destination_path = FOLDER
    task.destination_name = "FF_" + name
    task.factory = unreal.FontFileImportFactory()
    task.automated = task.replace_existing = task.save = True
    tools.import_asset_tasks([task])
unreal.log("Fonts: %s" % ", ".join(library.list_assets(FOLDER)))
