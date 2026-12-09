"""Run with GIMP 3's Python batch interpreter; keep a layered XCF master."""
from gi.repository import Gimp, Gio
from pathlib import Path
root=Path.cwd();src=root/'assets/art-source/m8c-r3/anime-water.png';master=root/'assets/art-source/m8c-r3/anime-water-gimp.xcf';out=root/'assets/art-source/m8c-r3/anime-water-gimp.png'
image=Gimp.file_load(Gimp.RunMode.NONINTERACTIVE,Gio.File.new_for_path(str(src)))
base=image.get_layers()[0];base.set_name('Generated painted water base')
layer=base.copy();image.insert_layer(layer,None,0);layer.set_name('Gentle contrast');layer.set_mode(Gimp.LayerMode.SOFTLIGHT);layer.set_opacity(12.0)
if not Gimp.file_save(Gimp.RunMode.NONINTERACTIVE,image,Gio.File.new_for_path(str(master))):raise RuntimeError('XCF save failed')
procedure=Gimp.get_pdb().lookup_procedure('file-png-export');config=procedure.create_config()
config.set_property('run-mode',Gimp.RunMode.NONINTERACTIVE);config.set_property('image',image);config.set_property('file',Gio.File.new_for_path(str(out)))
result=procedure.run(config)
if result.index(0)!=Gimp.PDBStatusType.SUCCESS:raise RuntimeError('GIMP PNG export failed')
print('GIMP_WATER_OK',master,out)
