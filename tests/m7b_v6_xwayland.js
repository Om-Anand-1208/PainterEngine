import Clutter from 'gi://Clutter';
import Shell from 'gi://Shell';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import * as Scripting from 'resource:///org/gnome/shell/ui/scripting.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

export async function run() {
    Main.overview.hide();
    const launch = new Gio.SubprocessLauncher({ flags: Gio.SubprocessFlags.NONE });
    launch.setenv('WAYLAND_DISPLAY','gnome-shell-test-display',true);
    console.log('Nested compositor DISPLAY=' + GLib.getenv('DISPLAY'));
    launch.setenv('SDL_VIDEO_DRIVER','x11',true);
    launch.setenv('VK_LAYER_VALIDATE_SYNC','1',true);
    const p = launch.spawnv(['stdbuf','-oL',GLib.getenv('M2_TEST_ENGINE'),'--asset',GLib.getenv('M3_TEST_ASSET'),'--foliage-mips','coverage','--lighting','shadow','--art','painterly']);
    let win;
    for (let i=0; i<400 && !win; ++i) {
        await Scripting.sleep(70);
        win = global.get_window_actors().map(a => a.meta_window).find(w => w.title === 'Painter Engine');
    }
    if (!win) throw Error('Test window missing');
    await Scripting.sleep(500);
    if (win.maximized_horizontally || win.maximized_vertically) win.unmaximize();
    await Scripting.sleep(250);
    win.move_resize_frame(false, 50, 60, 900, 510);
    await Scripting.sleep(400);
    win.minimize();
    await Scripting.sleep(850);
    if (!win.minimized) throw Error('Expected minimized window');
    win.unminimize();
    win.activate(global.get_current_time());
    await Scripting.sleep(800);
    if (win.minimized) throw Error('Expected restored window');
    win.delete(global.get_current_time());
    await p.wait_check_async(null);
    console.log('Nested XWayland compositor resize/minimize/restore/close sequence passed');
}
