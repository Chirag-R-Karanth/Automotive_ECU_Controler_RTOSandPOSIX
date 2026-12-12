#include "trace.h"
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int fd = -1;
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "vcan0"))) {
        fprintf(stderr, "Usage: can [vcan0] < run.csv\n");
        return 1;
    }
    if (argc == 2) {
        struct sockaddr_can addr = {.can_family = AF_CAN,
                                    .can_ifindex = if_nametoindex("vcan0")};
        fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (!addr.can_ifindex || fd < 0 ||
            bind(fd, (struct sockaddr *)&addr, sizeof addr)) {
            perror("SocketCAN vcan0");
            return 1;
        }
    }
    Sample s;
    while (read_sample(&s)) {
        struct can_frame frame = {.can_id = 0x321, .can_dlc = 8,
            .data = {s.rpm >> 8, s.rpm & 255, s.temp + 40, s.pedal,
                     s.torque, s.fan, s.valid, s.miss}};
        if (fd < 0) {
            printf("321#");
            for (int i = 0; i < 8; ++i) printf("%02X", frame.data[i]);
            puts("");
        } else if (write(fd, &frame, sizeof frame) != sizeof frame) {
            perror("CAN write");
            return 1;
        }
    }
    if (fd >= 0) close(fd);
}
