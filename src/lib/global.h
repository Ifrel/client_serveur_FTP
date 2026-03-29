#ifndef GLOBAL_H
#define GLOBAL_H
#include "colors.h"
#include "csapp.h"
#include "debug.h"

#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
// #define _GNU_SOURCE 1
#include <sys/socket.h>
#include <sys/stat.h>

// https://gcc.gnu.org/onlinedocs/gcc-3.4.3/cpp/Stringification.html
#define xstr(s) str(s)
#define str(s) #s

#define __unused __attribute__((unused))
#define __packed __attribute__((packed))

#define TRUE 1
#define FALSE 0
#define MAX(a, b) (a > b ? a : b)

// Port d'écoute par défaut du serveur
#define PORT_ECOUTE_SERVEUR 2121
#define PORT_ESCLAVE 2026

static inline int exists(char *filename) {
    struct stat st;
    return stat(filename, &st) != -1;
}

static inline uint32_t file_size(char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0)
        return (uint32_t) st.st_size;
    return 0;
}

static inline void Mkdir(char *dirname) {
    if (!exists(dirname)) {
        mkdir(dirname, 0700);
    }
}

static inline struct sockaddr_in get_server_infos(char *hostname, int port) {
    struct addrinfo hints;
    struct addrinfo *slave_info;
    struct sockaddr_in *slave_addr;

    memset((void *) &hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET; /* we only care about IPv4 addresses */

    Getaddrinfo(hostname, NULL, &hints, &slave_info);
    if ((slave_info == NULL) || (slave_info->ai_addr == NULL)) {
        app_error("getaddrinfo returned weird result");
    }
    slave_addr           = (struct sockaddr_in *) (slave_info->ai_addr);
    slave_addr->sin_port = port;
    freeaddrinfo(slave_info);

    return *slave_addr;
}

static inline void print_err(char *format, ...) {
    va_list args;

    va_start(args, format);
    fprintf(stderr, BOLD RED "[Error]:  " RESET);

    vfprintf(stderr, format, args);

    va_end(args);
}

static inline void usage(char *progname, size_t nb_flags, struct option *longopts, char ***desc) {
    (void) progname;
    (void) nb_flags;
    (void) longopts;
    (void) desc;
    return;

    // fprintf(stderr, "usage: %s ", progname);
    //
    // size_t longest   = 0;
    // size_t curr_size = 0;
    // size_t arg_size  = 0;
    // for (size_t i = 0; i < nb_flags; i++) {
    //     arg_size  = strlen(desc[i][1]);
    //     curr_size = strlen(longopts[i].name);
    //     fprintf(stderr, "[-%c%s%s%s] ", longopts[i].val, (arg_size > 0 ? " <" : ""), desc[i][1], (arg_size > 0 ? ">" : ""));
    //     longest = MAX(longest, curr_size);
    // }
    // fprintf(stderr, "\n\n");
    //
    // fprintf(stderr, "Flags :\n");
    // for (size_t i = 0; i < nb_flags; i++) {
    //     fprintf(stderr, "-%c, --%s", longopts[i].val, longopts[i].name);
    //     for (size_t j = 0; j < longest - strlen(longopts[i].name); j++) {
    //         fprintf(stderr, " ");
    //     }
    //     fprintf(stderr, "   %s\n", desc[i][0]);
    // }
}

#endif // GLOBAL_H
