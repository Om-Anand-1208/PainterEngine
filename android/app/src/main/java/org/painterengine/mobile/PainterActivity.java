package org.painterengine.mobile;

import android.util.Log;
import org.libsdl.app.SDLActivity;
import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;

public final class PainterActivity extends SDLActivity {
    @Override protected String[] getLibraries() { return new String[]{"SDL3","main"}; }

    private String preset(String key, String fallback, String... allowed) {
        String value=getIntent().getStringExtra(key);
        for (String candidate : allowed) if (candidate.equals(value)) return candidate;
        return fallback;
    }

    @Override protected String[] getArguments() {
        try {
            Path root=PainterAssets.stage(getFilesDir().toPath().resolve("painter-assets"), path -> getAssets().open(path));
            String scene=preset("painter_scene","valley","arch","tree","temple","valley");
            String lighting=preset("painter_lighting","shadow","lit","shadow");
            String art=preset("painter_art","standard","standard","hybrid","painterly");
            String atmosphere=preset("painter_atmosphere","daylight","off","daylight");
            String shadow=preset("painter_shadow_size","512","512","1024");
            String run=preset("painter_run","interactive","interactive","short");
            String explore=preset("painter_explore", run.equals("interactive") && scene.equals("valley") ? "on" : "off", "on", "off");
            String name=scene.equals("arch") ? "arch.glb" : scene.equals("tree") ? "tree.glb" : scene.equals("temple") ? "classical-temple.glb" : "valley-courtyard.glb";
            ArrayList<String> args=new ArrayList<>(Arrays.asList("--asset",root.resolve("scenes").resolve(name).toString(),
                "--shader-dir",root.resolve("shaders").toString(),"--art",art,"--lighting",lighting,
                "--environment",atmosphere,"--foliage-mips","ordinary","--benchmark"));
            if(explore.equals("on")) args.addAll(Arrays.asList("--explore",root.resolve("scenes/mannequin.glb").toString()));
            if(lighting.equals("shadow")) args.addAll(Arrays.asList("--shadow-size",shadow));
            if(run.equals("short")) args.addAll(Arrays.asList("--frames","360"));
            if(scene.equals("tree")) args.addAll(Arrays.asList("--foliage-view","mid"));
            else if(scene.equals("temple")) args.addAll(Arrays.asList("--courtyard-view","overview"));
            else if(scene.equals("valley")) args.addAll(Arrays.asList("--courtyard-view","eye"));
            Log.i("PainterEngine","PAINTER_BOOT scene="+scene+" lighting="+lighting+" art="+art+" atmosphere="+atmosphere+" shadow="+shadow+" run="+run+" explore="+explore);
            return args.toArray(new String[0]);
        } catch(IOException error) {
            Log.e("PainterEngine","Asset bootstrap failed",error);
            return new String[]{"--android-bootstrap-failed"};
        }
    }
}
