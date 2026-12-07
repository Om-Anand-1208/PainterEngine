package org.painterengine.mobile;
import java.io.*;
import java.nio.file.*;
import java.util.Comparator;
public final class PainterAssetsTest {
    public static void main(String[] args) throws Exception {
        Path root=Files.createTempDirectory("painter-stage-");
        try {
            PainterAssets.stage(root,n->new ByteArrayInputStream(n.getBytes("UTF-8")));
            for(String n:PainterAssets.REQUIRED)
                if(!Files.readString(root.resolve(n)).equals(n))throw new AssertionError(n);
            PainterAssets.stage(root,n->new ByteArrayInputStream(new byte[]{9}));
            for(String n:PainterAssets.REQUIRED)
                if(Files.readAllBytes(root.resolve(n))[0]!=9)throw new AssertionError("stale");
            boolean rejected=false;
            try{PainterAssets.stage(root,n->new ByteArrayInputStream(new byte[0]));}
            catch(IOException e){rejected=true;}
            if(!rejected||Files.readAllBytes(root.resolve(PainterAssets.REQUIRED.get(0)))[0]!=9)
                throw new AssertionError("empty input");
            try(var files=Files.walk(root)) {
                if(files.anyMatch(p->p.toString().endsWith(".tmp")))throw new AssertionError("temp leak");
            }
            System.out.println("PASS: private staging helper, replacement, empty asset rejection, temporary cleanup");
        } finally {
            try(var files=Files.walk(root)){for(Path p:files.sorted(Comparator.reverseOrder()).toList())Files.delete(p);}
        }
    }
}
