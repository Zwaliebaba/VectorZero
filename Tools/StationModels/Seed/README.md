# The seed of the station models (retired, ADR-076)

These scripts built the 26 parts in code on Blender's geometry kernel (C-15, ADR-072), one function a part on `Kit.py`, and baked them into one binary table. **They were run once more, on 16 December 2026, to write the files the game now reads, `GameData/Models/<Part>.obj` and `Materials.mtl`, and are retired.** The models are edited by hand in Blender from then on (`Tools/StationModels/README.md`, section 1).

**Running `Bake.py` again would overwrite every hand edit in `GameData/Models/`.** Do not, unless the owner asks to throw the edits away. `Bake.py --check` writes nothing: it builds the parts and says whether the committed files are still what the scripts write, which holds only until the first edit.

- `Keel.py`, `Depot.py`, `Shipyard.py`, `Habitat.py`, `Dock.py`, `Command.py`, `Lab.py`, `Array.py`, `Frames.py`, `Shield.py`, `Hulls.py`: the parts, each family's script, gathered by `Parts.py`.
- `Kit.py`: the shapes they are built from, and the materials' order.
- `Bake.py`: builds every part, lays them out as the old table ("VZM1", ADR-072) in memory, writes them with `WriteObj.py` and reads the files back with `../ObjModel.py`, which must give the same table byte for byte.
- `WriteObj.py`: writes a table in the old layout as one OBJ file a part and the shared MTL. It wrote the seed from NeuronClient/Model/StationParts.bin as the scripts last baked it, before that file was deleted.
- `Assembly.py`: which parts make which module at which level, as `Tools/StationModels/README.md` section 4 tables them. It is kept as the record of those tables, and `../Render.py` places the parts of its pictures by it; the game does not import it.

They need Python 3.13 and `bpy` 5.3.1, as `../requirements.txt` pins it:

```sh
python3 Tools/StationModels/Seed/Bake.py --check    # build, and say whether the committed files are what the scripts write
python3 Tools/StationModels/Seed/Assembly.py        # print the table of modules
```

On 16 December 2026, on `bpy` 5.3.1, the old `Bake.py --check` found the committed table was what the scripts baked; `WriteObj.py` wrote the files from it; and the new `Bake.py --check` found the files were what the scripts write and read back as their table, byte for byte.
