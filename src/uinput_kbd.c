#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <linux/uinput.h>

struct pkt { uint16_t type, code; int32_t value; };

int main(void) {
    int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0) { perror("open /dev/uinput"); return 1; }

    ioctl(fd, UI_SET_EVBIT, EV_KEY);
    ioctl(fd, UI_SET_EVBIT, EV_SYN);
    for (int k = 1; k < 248; k++) ioctl(fd, UI_SET_KEYBIT, k);

    struct uinput_user_dev uidev;
    memset(&uidev, 0, sizeof(uidev));
    snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, "PC-Remote-Keyboard");
    uidev.id.bustype = BUS_USB;
    uidev.id.vendor  = 0x046d;
    uidev.id.product = 0xc31c;
    uidev.id.version = 1;

    if (write(fd, &uidev, sizeof(uidev)) < 0) { perror("write uidev"); return 1; }
    if (ioctl(fd, UI_DEV_CREATE) < 0) { perror("UI_DEV_CREATE"); return 1; }
    fprintf(stderr, "[uinput_kbd] virtual keyboard created and ready\n");
    fflush(stderr);

    struct pkt p;
    while (read(STDIN_FILENO, &p, sizeof(p)) == sizeof(p)) {
        struct input_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.type = p.type;
        ev.code = p.code;
        ev.value = p.value;
        if (write(fd, &ev, sizeof(ev)) < 0) break;
        if (p.type == EV_KEY) {
            memset(&ev, 0, sizeof(ev));
            ev.type = EV_SYN;
            ev.code = SYN_REPORT;
            ev.value = 0;
            if (write(fd, &ev, sizeof(ev)) < 0) break;
        }
    }

    ioctl(fd, UI_DEV_DESTROY);
    close(fd);
    return 0;
}
