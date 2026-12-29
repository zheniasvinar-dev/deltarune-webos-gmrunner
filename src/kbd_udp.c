#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <linux/input.h>

static int g_fd = -1;
static void cleanup(int sig) {
    (void)sig;
    if (g_fd >= 0) ioctl(g_fd, EVIOCGRAB, 0);
    _exit(0);
}

int main(int argc, char** argv) {
    const char* dev = argc > 1 ? argv[1] : "/dev/input/by-id/usb-CHICONY_HP_Basic_USB_Keyboard-event-kbd";
    const char* ip = argc > 2 ? argv[2] : "192.168.31.22";
    int port = argc > 3 ? atoi(argv[3]) : 5555;

    g_fd = open(dev, O_RDONLY);
    if (g_fd < 0) { perror(dev); return 1; }
    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
    if (ioctl(g_fd, EVIOCGRAB, 1) < 0) { perror("EVIOCGRAB"); return 1; }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);

    fprintf(stderr, "[kbd_udp] grabbed %s -> UDP %s:%d\n", dev, ip, port);
    fflush(stderr);

    struct input_event ev;
    while (read(g_fd, &ev, sizeof(ev)) == sizeof(ev)) {
        if (ev.type == EV_KEY && (ev.value == 0 || ev.value == 1)) {
            uint16_t pkt[2] = { ev.code, (uint16_t)ev.value };
            sendto(sock, pkt, sizeof(pkt), 0, (struct sockaddr*)&addr, sizeof(addr));
        }
    }
    cleanup(0);
    return 0;
}
