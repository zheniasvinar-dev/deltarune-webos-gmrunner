#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <signal.h>
#include <linux/input.h>

struct pkt { uint16_t type, code; int32_t value; };

static int g_fd = -1;
static void cleanup(int sig) {
    (void)sig;
    if (g_fd >= 0) ioctl(g_fd, EVIOCGRAB, 0);
    _exit(0);
}

int main(int argc, char** argv) {
    const char* dev = argc > 1 ? argv[1] : "/dev/input/by-id/usb-CHICONY_HP_Basic_USB_Keyboard-event-kbd";
    g_fd = open(dev, O_RDONLY);
    if (g_fd < 0) { perror(dev); return 1; }
    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
    if (ioctl(g_fd, EVIOCGRAB, 1) < 0) {
        perror("EVIOCGRAB");
        return 1;
    }
    fprintf(stderr, "[kbd_forward] grabbed %s exclusively\n", dev);
    fflush(stderr);
    struct input_event ev;
    while (read(g_fd, &ev, sizeof(ev)) == sizeof(ev)) {
        if (ev.type == EV_KEY) {
            struct pkt p = { ev.type, ev.code, ev.value };
            if (write(STDOUT_FILENO, &p, sizeof(p)) != sizeof(p)) break;
        }
    }
    cleanup(0);
    return 0;
}
