package org.painterengine.mobile;

import android.util.Log;
import org.libsdl.app.SDLActivity;
import java.nio.file.Path;
import java.io.IOException;

// Copy this and PainterAssets into the pinned upstream SDL Android template.
// Keep its Activity lifecycle/native bindings; do not replace SDLActivity itself.
public final class PainterActivity extends SDLActivity {
    @Override protected String[] getLibraries() {return new String[]{"SDL3","main"};}
    @Override protected String[] getArguments() {
        try {
            Path root=PainterAssets.stage(getFilesDir().toPath().resolve("painter-assets"),
                                         path->getAssets().open(path));
            String scene=getIntent().getStringExtra("painter_scene");
            String mode=getIntent().getStringExtra("painter_mode");
            String name="valley-courtyard.glb";
            String[] view={"--courtyard-view","eye"};
            if("arch".equals(scene)){name="arch.glb";view=new String[]{};}
            if("tree".equals(scene)){name="tree.glb";view=new String[]{"--foliage-view","mid"};}
            java.util.ArrayList<String> args=new java.util.ArrayList<>(java.util.Arrays.asList(
                "--asset",root.resolve("scenes").resolve(name).toString(),
                "--shader-dir",root.resolve("shaders").toString(),
                "--art","standard","--lighting","shadow","--shadow-size","512",
                "--environment","daylight"));
            if("lit".equals(mode)){
                int i=args.indexOf("--lighting");args.set(i+1,"lit");
                i=args.indexOf("--shadow-size");args.remove(i+1);args.remove(i);
            }
            if("off".equals(mode))args.set(args.indexOf("--environment")+1,"off");
            args.addAll(java.util.Arrays.asList(view));
            Log.i("PainterEngine","PAINTER_BOOT scene="+name+" mode="+mode);
            return args.toArray(new String[0]);
        } catch(IOException e){
            Log.e("PainterEngine","Asset bootstrap failed",e);
            // An explicit parse failure, not a silent switch to a desktop demo.
            return new String[]{"--android-bootstrap-failed"};
        }
    }
}
