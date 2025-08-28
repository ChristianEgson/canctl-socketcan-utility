
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <strings.h>
#include <errno.h>

//#include <linux/if.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

#include <linux/can.h>
#include <linux/can/raw.h>

// prototyping
void do_tx(int sock, long id, unsigned char* data, int bytes_parsed);
void do_rx(int sock);
int init_can_socket(const char* interf_name);
int init_can_filters(int sockfd, long can_id, long can_mask);

int main(int argc, char* argv[]) {

    char* interface_name = NULL;
    char* interface_mode = NULL;
    char* interface_data = NULL;
    char* filter = NULL;
    char* filter_id_str = NULL;
    char* filter_mask_str = NULL;
    long filter_id;
    long filter_mask;
    long interface_id;
    unsigned char data[8] = {0};
    int opt;
    int bytes_parsed = 0;

    char *endptr;
    errno = 0;


    static struct option cli_opts[] = {
        {"interface", required_argument, NULL, 'i'},
        {"mode", required_argument, NULL, 'm'},
        {"id", required_argument, NULL, 'I'},
        {"data", required_argument, NULL, 'd'},
        {"filter", required_argument, NULL, 'f'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "i:m:I:d:f:", cli_opts, NULL)) != -1) {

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

            case 'I':
                interface_id = strtol(optarg, &endptr, 16);
                if (errno != 0 && *endptr != '\0') {
                    perror("Conversion of ID was unsuccessful.\n");
                    exit(EXIT_FAILURE);
                }
                break;

            case 'd':
                interface_data = optarg; 
                int data_len = strlen(interface_data);

                if (data_len > 16) {
                    fprintf(stderr, "Error: Data payload cannot be larger than 16 characters.\n");
                    exit(EXIT_FAILURE);
                }

                if ((data_len % 2) != 0) {
                    fprintf(stderr, "Error: Data payload must be an even number of hex characters.\n");
                    exit(EXIT_FAILURE);

                }

                if (data_len == 0) {
                    fprintf(stderr, "Error: Data payload was not provided.\n");
                    exit(EXIT_FAILURE);

                }

                bytes_parsed = data_len / 2;

                for (int i = 0; i < (int)(strlen(interface_data)/2); i++) {
                    if (sscanf(interface_data + (i * 2), "%2hhx", &data[i]) != 1) {
                        fprintf(stderr, "Error: Invalid hex character in data payload.\n");
                        exit(EXIT_FAILURE);
                    }
                }
                break;

            case 'f':
                filter = optarg;

                filter_id_str = strtok(optarg, ":");
                if (filter_id_str == NULL) {
                    fprintf(stderr, "Error: Malformed filter. Missing ID.\n");
                    exit(EXIT_FAILURE);
                }

                filter_mask_str = strtok(NULL, ":");
                if (filter_mask_str == NULL) {
                    fprintf(stderr, "Error: Malformed filter. Missing Mask.\n");
                    exit(EXIT_FAILURE);
                } 

                errno = 0;
                filter_id = strtol(filter_id_str, &endptr, 16);
                if (errno != 0 || *endptr != '\0') {
                    perror("Error: Invalid hexadecimal value for filter ID.\n");
                    exit(EXIT_FAILURE);
                }


                errno = 0;
                filter_mask = strtol(filter_mask_str, &endptr, 16);
                if (errno != 0 || *endptr != '\0') {
                    perror("Error: Invalid hexadecimal value for filter mask.\n");
                    exit(EXIT_FAILURE);
                }
                break;

            default:
                fprintf(stderr, "Usage: %s -i <interface> -m <mode> -I <id> -d <data> -f <filter>\n", argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    if (!interface_name || !interface_mode) {
        fprintf(stderr, "Entries for both --interface and --mode are required\n.");
        exit(EXIT_FAILURE);
    }

    if (strcasecmp(interface_mode, "tx") == 0 && (interface_id == 0 || bytes_parsed == 0)) {
        fprintf(stderr, "Error: Transmit mode (tx) requires --id and --data arguments.\n");
        exit(EXIT_FAILURE);
    }


    int sockfd = init_can_socket(interface_name);
    if (sockfd < 0) {
        return EXIT_FAILURE;
    }

    if (strcasecmp(interface_mode, "tx") == 0){
        do_tx(sockfd, interface_id, data, bytes_parsed);
    }
    else if (strcasecmp(interface_mode, "rx") == 0) {
        if (filter != NULL) {
            if (init_can_filters(sockfd, filter_id, filter_mask) != 0) {
                close(sockfd);
                return EXIT_FAILURE;
            }
        }
        do_rx(sockfd);
    }

    close(sockfd);

    return EXIT_SUCCESS;
}

void do_tx(int sockfd, long id, unsigned char* data, int bytes_parsed) {
    
    struct can_frame frame;

    frame.can_id = id;
    frame.can_dlc = bytes_parsed;
    memcpy(frame.data, data, bytes_parsed);
    int num_bytes_sent = 0;

    num_bytes_sent = write(sockfd, &frame, sizeof(frame));

    if (num_bytes_sent < 0) {
            perror("transmit error.\n");
        }

        if (num_bytes_sent != (int)sizeof(frame)) {
            fprintf(stderr, "Incomplete CAN frame sent.\n");
        }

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

        if (num_bytes_read != (int)sizeof(frame)) {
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

int init_can_socket(const char* interf_name){

    int sockfd;
    struct ifreq ifr;
    struct sockaddr_can address;

    // create socket
    if ((sockfd = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
        perror("Error creating socket");
        return -1;
    }

    // obtain interface index
    strcpy(ifr.ifr_name, interf_name);
    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl error");
        close(sockfd); // socket is cleaned up upon failure
        return -1;
    }

    // bind the socket to the given (via input) interface
    address.can_family = AF_CAN;
    address.can_ifindex = ifr.ifr_ifindex;
    if (bind(sockfd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind error");
        close(sockfd);
        return -1;
    }

    printf("Socket has been successfully created and bound to interface: %s\n", interf_name);
    return sockfd;
    }

    int init_can_filters(int sockfd, long can_id, long can_mask) {

        struct can_filter can_filter;

        can_filter.can_id = can_id;
        can_filter.can_mask = can_mask;

        if (setsockopt(sockfd, SOL_CAN_RAW, CAN_RAW_FILTER, &can_filter, sizeof(can_filter)) < 0) {
            perror("setsockopt failed\n");
            return -1;
        }

        return 0;
    }