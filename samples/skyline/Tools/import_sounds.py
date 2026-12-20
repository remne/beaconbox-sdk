# Copyright Remne Technologies AB.
"""Imports Sounds/*.wav into /Game/Sounds. The files are made by Tools/sounds.py."""

import glob
import os

import unreal

LOOPS = ("S_Wind", "S_Wheel", "S_Slide", "S_Music")
library = unreal.EditorAssetLibrary
done = []
for file in sorted(glob.glob(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Sounds/*.wav")):
    name = os.path.splitext(os.path.basename(file))[0]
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
