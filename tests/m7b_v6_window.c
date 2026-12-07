#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    Display *d = XOpenDisplay(NULL);
    if (!d || argc < 3) return 1;
    Window root = DefaultRootWindow(d), win = 0;
    unsigned char *data = NULL;
    Atom type; int format; unsigned long n, after;
    XGetWindowProperty(d, root, XInternAtom(d, "_NET_CLIENT_LIST", False), 0, 4096, False,
        XA_WINDOW, &type, &format, &n, &after, &data);
    for (unsigned long i = 0; i < n; ++i) {
        Window w = ((Window *)data)[i]; char *name = NULL;
        if (XFetchName(d, w, &name) && name) {
            if (!strcmp(name, argv[1])) win = w;
            XFree(name);
        }
    }
    if (data) XFree(data);
    if (!win) return 2;
    if (!strcmp(argv[2], "id")) printf("0x%lx\n", win);
    if (!strcmp(argv[2], "state")) {
        XWindowAttributes attrs; XGetWindowAttributes(d,win,&attrs);
        Atom actual; int bits; unsigned long count, remain; unsigned char* value=NULL;
        XGetWindowProperty(d,win,XInternAtom(d,"WM_STATE",False),0,2,False,AnyPropertyType,&actual,&bits,&count,&remain,&value);
        long state=value && count ? ((long*)value)[0] : -1;
        printf("map_state=%d WM_STATE=%ld\n",attrs.map_state,state);if(value)XFree(value);
    }
    if (!strcmp(argv[2], "min")) XIconifyWindow(d, win, DefaultScreen(d));
    if (!strcmp(argv[2], "restore")) {
        XMapRaised(d, win); // ICCCM deiconify before requesting activation.
        XEvent e = {0}; e.xclient.type = ClientMessage; e.xclient.window = win;
        e.xclient.message_type = XInternAtom(d, "_NET_ACTIVE_WINDOW", False); e.xclient.format = 32;
        e.xclient.data.l[0] = 2; e.xclient.data.l[1] = CurrentTime;
        XSendEvent(d, root, False, SubstructureNotifyMask | SubstructureRedirectMask, &e);
    }
    if (!strcmp(argv[2], "resize") && argc == 5) XResizeWindow(d, win, atoi(argv[3]), atoi(argv[4]));
    if (!strcmp(argv[2], "close")) {
        XEvent e = {0}; e.xclient.type = ClientMessage; e.xclient.window = win;
        e.xclient.message_type = XInternAtom(d, "WM_PROTOCOLS", False); e.xclient.format = 32;
        e.xclient.data.l[0] = XInternAtom(d, "WM_DELETE_WINDOW", False);
        XSendEvent(d, win, False, NoEventMask, &e);
    }
    XSync(d,False); XCloseDisplay(d); return 0;
}
