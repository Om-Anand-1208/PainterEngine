package org.painterengine.mobile;

import android.util.Log;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.content.pm.ApplicationInfo;
import org.libsdl.app.SDLActivity;
import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;

public final class PainterActivity extends SDLActivity {
    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if ((getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0
                && ("spread".equals(getIntent().getStringExtra("painter_probe")) || "spread3".equals(getIntent().getStringExtra("painter_probe")))) {
            new Handler(Looper.getMainLooper()).postDelayed(() -> {
                if (mSurface != null) PinchProbe.spread(mSurface,"spread3".equals(getIntent().getStringExtra("painter_probe")) ? 3.f : 2.f);
            }, 4000);
        }
    }
    @Override protected String[] getLibraries() { return new String[]{"SDL3","main"}; }

    private String preset(String key, String fallback, String... allowed) {
        String value=getIntent().getStringExtra(key);
        for (String candidate : allowed) if (candidate.equals(value)) return candidate;
        return fallback;
    }

    private String strictPreset(String key, String fallback, String... allowed) {
        String value=getIntent().getStringExtra(key);
        if (value==null) return fallback;
        for (String candidate : allowed) if (candidate.equals(value)) return candidate;
        throw new IllegalArgumentException("Invalid "+key);
    }

    @Override protected String[] getArguments() {
        try {
            Path root=PainterAssets.stage(getFilesDir().toPath().resolve("painter-assets"), path -> getAssets().open(path));
            String scene=preset("painter_scene","jungle-r5-authored","arch","tree","temple","valley","pool","m8c-hero-study","m8cr3-corner","jungle-lake","jungle-r4","jungle-r5","jungle-r5-art","jungle-r5-authored",
                "m8cr2-rock-raw","m8cr2-rock-current","m8cr2-rock-anime","m8cr2-wood-raw","m8cr2-wood-current","m8cr2-wood-anime");
            String lighting=preset("painter_lighting","shadow","lit","shadow");
            String art=preset("painter_art","standard","standard","anime","hybrid","painterly");
            // The authored lake has large, close foreground shadow receivers.
            // Use the existing four-tap filter only in its supported colour modes.
            String authoredSoft=scene.equals("jungle-r5-authored") && (art.equals("standard")||art.equals("anime")) ? "pcf4" : "hard";
            String shadowFilter=preset("painter_shadow_filter",authoredSoft,"hard","pcf4");
            String atmosphere=preset("painter_atmosphere","daylight","off","daylight");
            String shadow=preset("painter_shadow_size","512","512","1024","2048");
            String run=preset("painter_run","interactive","interactive","short");
            boolean r4family=scene.equals("jungle-r4")||scene.equals("jungle-r5")||scene.equals("jungle-r5-art")||scene.equals("jungle-r5-authored");
            String explore=preset("painter_explore", run.equals("interactive") && (scene.equals("valley")||scene.equals("pool")||scene.equals("m8cr3-corner")||(scene.equals("jungle-lake")||r4family)) ? "on" : "off", "on", "off");
            String name=scene.equals("jungle-r5-authored") ? "jungle-lake-r5-authored.glb" : scene.equals("jungle-r5-art") ? "jungle-lake-r5-art.glb" : scene.equals("jungle-r5") ? "jungle-lake-r5.glb" : r4family ? "jungle-lake-r4.glb" : scene.equals("jungle-lake") ? "jungle-lake.glb" : scene.equals("m8cr3-corner") ? "m8cr3-corner.glb" : scene.startsWith("m8cr2-") ? scene+".glb" : scene.equals("arch") ? "arch.glb" : scene.equals("tree") ? "tree.glb" : scene.equals("temple") ? "classical-temple.glb" : scene.equals("pool") ? "pool-courtyard.glb" : scene.equals("m8c-hero-study") ? "m8c-hero-study.glb" : "valley-courtyard.glb";
            ArrayList<String> args=new ArrayList<>(Arrays.asList("--asset",root.resolve("scenes").resolve(name).toString(),
                "--shader-dir",root.resolve("shaders").toString(),"--art",art,"--lighting",lighting,
                "--environment",atmosphere,"--foliage-mips","ordinary","--benchmark"));
            args.addAll(Arrays.asList("--shadow-filter",shadowFilter));
            String sky=strictPreset("painter_sky",(scene.equals("m8cr3-corner")||(scene.equals("jungle-lake")||r4family)) ? "painted" : "analytic","analytic","painted");
            if(sky.equals("painted")) {
                if(!atmosphere.equals("daylight")) throw new IllegalArgumentException("Painted sky requires daylight");
                args.addAll(Arrays.asList("--sky-panorama",root.resolve("skies/m8cr3-panorama.png").toString()));
            }
            if(r4family) {
                String waterStyle=strictPreset("painter_water_style","clear","clear","jade","bright","legacy");
                if(!waterStyle.equals("legacy"))args.addAll(Arrays.asList("--water-texture",root.resolve("waters").resolve(waterStyle+".png").toString()));
                String wind=strictPreset("painter_wind","breeze","calm","breeze","windy");
                args.addAll(Arrays.asList("--lake-wind",wind));
                Log.i("PainterEngine","PAINTER_WATER_STYLE style="+waterStyle+" wind="+wind);
            }
            if(explore.equals("on")) args.add("--explore");
            // Old presets remain off by default. Pool is the new opt-in demo.
            String effects=strictPreset("painter_effects",(scene.equals("pool")||scene.equals("m8cr3-corner")||(scene.equals("jungle-lake")||r4family))&&atmosphere.equals("daylight")?"all":"off","off","clouds","water","all");
            String style=strictPreset("painter_daylight_style",(scene.equals("pool")||scene.equals("m8cr3-corner")||(scene.equals("jungle-lake")||r4family))&&atmosphere.equals("daylight")?"anime":"classic","classic","anime");
            args.addAll(Arrays.asList("--daylight-style",style,"--clouds",effects.equals("clouds")||effects.equals("all")?"on":"off","--water",effects.equals("water")||effects.equals("all")?"on":"off"));
            String phase=getIntent().getStringExtra("painter_phase");
            if (phase != null) {
                if (!phase.equals("0") && !phase.equals("0.2")) throw new IllegalArgumentException("Invalid painter_phase");
                args.addAll(Arrays.asList("--effect-phase",phase));
            }
            Log.i("PainterEngine","PAINTER_EFFECTS mode="+effects+" style="+style+" phase="+(phase==null ? "animated" : phase));
            String quality=getIntent().getStringExtra("painter_quality");
            if(quality!=null) {
                if(!Arrays.asList("low","medium","high","ultra").contains(quality))throw new IllegalArgumentException("Invalid painter_quality");
                args.addAll(Arrays.asList("--quality",quality));
            }
            String scale=getIntent().getStringExtra("painter_render_scale");
            if(scale!=null)args.addAll(Arrays.asList("--render-scale",scale));
            String cap=getIntent().getStringExtra("painter_fps_cap");
            if(cap!=null)args.addAll(Arrays.asList("--fps-cap",cap));
            // An explicit benchmark override may replace the preset. Ordinary
            // icon launches must let the saved native quality select its map.
            if(lighting.equals("shadow") && getIntent().getStringExtra("painter_shadow_size")!=null) args.addAll(Arrays.asList("--shadow-size",shadow));
            if(run.equals("short")) args.addAll(Arrays.asList("--frames","360"));
            if(scene.equals("tree")) args.addAll(Arrays.asList("--foliage-view","mid"));
            else if(scene.equals("temple")) args.addAll(Arrays.asList("--courtyard-view","overview"));
            else if(scene.equals("valley")) args.addAll(Arrays.asList("--courtyard-view","eye"));
            else if(scene.equals("m8c-hero-study")) args.addAll(Arrays.asList("--courtyard-view","eye"));
            else if(scene.equals("m8cr3-corner")) args.addAll(Arrays.asList("--courtyard-view","eye"));
            else if((scene.equals("jungle-lake")||r4family)) args.addAll(Arrays.asList("--courtyard-view","eye","--fog-density","0.035"));
            else if(scene.startsWith("m8cr2-")) args.addAll(Arrays.asList("--courtyard-view","eye"));
            Log.i("PainterEngine","PAINTER_BOOT scene="+scene+" lighting="+lighting+" art="+art+" atmosphere="+atmosphere+" shadow="+shadow+" run="+run+" explore="+explore);
            return args.toArray(new String[0]);
        } catch(IOException | IllegalArgumentException error) {
            Log.e("PainterEngine","Asset bootstrap failed",error);
            return new String[]{"--android-bootstrap-failed"};
        }
    }
}
