package org.painterengine.mobile;

import java.io.*;
import java.nio.file.*;
import java.util.List;

public final class PainterAssets {
    private PainterAssets() {}
    public interface Source { InputStream open(String path) throws IOException; }
    public static final List<String> REQUIRED=java.util.Collections.unmodifiableList(java.util.Arrays.asList(
        "shaders/scene.vert.spv","shaders/scene.frag.spv",
        "shaders/shadow.vert.spv","shaders/shadow_mask.vert.spv",
        "shaders/shadow_mask.frag.spv","shaders/shadow_scene.frag.spv",
        "shaders/art_lit.frag.spv","shaders/art_shadow.frag.spv",
        "shaders/hybrid_lit.frag.spv","shaders/hybrid_shadow.frag.spv",
        "shaders/sky.vert.spv","shaders/sky.frag.spv","shaders/sky_painted.frag.spv","shaders/hud.vert.spv","shaders/hud.frag.spv","shaders/composite.vert.spv","shaders/composite.frag.spv",
        "waters/clear.png","waters/jade.png","waters/bright.png","skies/m8cr3-panorama.png","scenes/m8cr3-corner.glb","scenes/jungle-lake.glb","scenes/jungle-lake-r4.glb","scenes/jungle-lake-r5.glb","scenes/jungle-lake-r5-art.glb","scenes/jungle-lake-r5-authored.glb",
        "scenes/pool-courtyard.glb","scenes/arch.glb","scenes/tree.glb","scenes/valley-courtyard.glb","scenes/classical-temple.glb","scenes/m8c-hero-study.glb",
        "scenes/m8cr2-rock-raw.glb","scenes/m8cr2-rock-current.glb","scenes/m8cr2-rock-anime.glb",
        "scenes/m8cr2-wood-raw.glb","scenes/m8cr2-wood-current.glb","scenes/m8cr2-wood-anime.glb"));
    public static synchronized Path stage(Path root,Source source) throws IOException {
        Files.createDirectories(root);
        for(String name: REQUIRED) {
            Path dest=root.resolve(name);
            Files.createDirectories(dest.getParent());
            Path temp=Files.createTempFile(dest.getParent(),"painter-",".tmp");
            try {
                try(InputStream in=source.open(name); OutputStream out=Files.newOutputStream(temp)) {
                    byte[] buffer=new byte[65536];
                    long total=0; int n;
                    while((n=in.read(buffer))!=-1) {
                        if(n==0)throw new IOException("Zero-length read: "+name);
                        total+=n;
                        if(total>128L*1024*1024)throw new IOException("Oversized asset: "+name);
                        out.write(buffer,0,n);
                    }
                    if(total==0)throw new IOException("Empty asset: "+name);
                }
                // Fresh trusted APK bytes every launch; no stale version cache.
                // Same-directory rename is atomic where supported.
                try {Files.move(temp,dest,StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);}
                catch(AtomicMoveNotSupportedException e) {
                    Files.move(temp,dest,StandardCopyOption.REPLACE_EXISTING);
                }
            } finally {Files.deleteIfExists(temp);}
        }
        // Remove only the retired asset inside this app-owned staging directory.
        Files.deleteIfExists(root.resolve("scenes/mannequin.glb"));
        return root;
    }
}
