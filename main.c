
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <strings.h>

//#include <linux/if.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

#include <linux/can.h>
#include <linux/can/raw.h>

void do_tx(int sock);
void do_rx(int sock);



int main(int argc, char* argv[]) {

    char* interface_name = NULL;
    char* interface_mode = NULL;
    int opt;

    static struct option cli_opts[] = {
        {"interface", required_argument, NULL, 'i'},
        {"mode", required_argument, NULL, 'm'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "i:m:", cli_opts, NULL)) != -1) {

        switch (opt) {

            case 'i':
                interface_name = optarg;
                break;

            case 'm':
                interface_mode = optarg;
                if (strcasecmp(interface_mode, "tx") != 0 && strcasecmp(interface_mode, "rx") != 0) {
                    fprintf(stderr, "%s, is an invalid mode.\n", interface_mode);
                    fprintf(stderr, "Incorrect Mode Selected. Please Select: 'TX' or 'RX'\n");
                    exit(EXIT_FAILURE);
                } 
                break;

            default:
                fprintf(stderr, "Usage: %s -i <interface> -m <mode>\n", argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (!interface_name || !interface_mode) {
        fprintf(stderr, "Entries for both --interface and --mode are required\n.");
        exit(EXIT_FAILURE);
    }

    // printf("%s", interface_name);
    // printf("%s", interface_mode);

    int sockfd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (sockfd < 0) {
        perror("Error creating socket");
        return EXIT_FAILURE;
    }

    struct ifreq ifr;
    strcpy(ifr.ifr_name, interface_name);

    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl error");
        return EXIT_FAILURE;
    }

    struct sockaddr_can address;
    address.can_family = AF_CAN;

    // set CAN interface index
    address.can_ifindex = ifr.ifr_ifindex;

    //bind the socket to the given (via input) interface
    if (bind(sockfd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind error");
        return EXIT_FAILURE;
    }

    printf("Socket has been successfully created and bound to interface: %s\n", interface_name);

    if (strcasecmp(interface_mode, "tx") == 0){
        do_rx(1);
    }
    else if (strcasecmp(interface_mode, "rx") == 0) {
        do_rx(2);
    }

    close(sockfd);

    return EXIT_SUCCESS;
    

}

void do_tx(int sockfd) {
    int sock = NULL;
}
void do_rx(int sockfd) {

    struct can_frame frame;
    int num_bytes_read;

    printf("Listening for CAN frames...\n");

    while (1) {
        num_bytes_read = read(sockfd, &frame, sizeof(frame));

        if (num_bytes_read < 0) {
            perror("read error.\n");
            break;
        }

        if (num_bytes_read < sizeof(frame)) {
            fprintf(stderr, "Incomplete CAN frame received.\n");
            continue;
        }

        printf("  ID: 0x%03X  [%d]  ", frame.can_id, frame.can_dlc);

        for (int i = 0; i < frame.can_dlc; i++) {
            printf("%02X ", frame.data[i]);
        }
        printf("\n");
    }

}    