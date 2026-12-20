# Copyright Remne Technologies AB.
"""Imports the Sounds/*.wav that are not in /Game/Sounds yet. The files are made by Tools/sounds.py.

To import a changed sound again, delete its .uasset while the editor is closed.
"""

import glob
import os

import unreal

LOOPS = ("S_Wind", "S_Wheel", "S_Slide", "S_Music")
library = unreal.EditorAssetLibrary
done = []
for file in sorted(glob.glob(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Sounds/*.wav")):
    name = os.path.splitext(os.path.basename(file))[0]
    # The editor crashes when it replaces a sound that is in use.
    if library.does_asset_exist("/Game/Sounds/" + name):
        continue
    task = unreal.AssetImportTask()
    task.filename = file
    task.destination_path = "/Game/Sounds"
    task.automated = task.replace_existing = task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = library.load_asset("/Game/Sounds/" + name)
    sound.set_editor_property("looping", name in LOOPS)
    library.save_loaded_asset(sound)
    done.append(name)
unreal.log("Sounds: " + ", ".join(done))
