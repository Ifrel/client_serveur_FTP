#include "debug.h"
#include "server_core.h"

#include <getopt.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>


void SIGINT_hdlr(int sig) {
    (void)sig;
    Kill(-getpgrp(), SIGTERM);
    // exit(0); // comme on envoie un SIGINT au groupe, tout processus fils qui reçoit un SIGINT envoie un SIGINT au groupe ... -> récursion infinie
}

// ----------------------------------------------------- //

struct option longopts[] = {{"help", no_argument, NULL, 'h'}, {"pool-size", required_argument, NULL, 'p'}, {NULL, 0, NULL, 0}};
char *desc[][2]          = {{"print this message", ""}, {"choose the number of worker process (default is 10)", "nb-procs"}, {0, 0}};

void usage(char *progname) {

    size_t nb_flags = (sizeof(longopts) / sizeof(longopts[0]) - 1);

    fprintf(stderr, "usage: %s ", progname);

    size_t longest   = 0;
    size_t curr_size = 0;
    size_t arg_size  = 0;
    for (size_t i = 0; i < nb_flags; i++) {
        arg_size  = strlen(desc[i][1]);
        curr_size = strlen(longopts[i].name);
        fprintf(stderr, "[-%c%s%s%s] ", longopts[i].val, (arg_size > 0 ? " <" : ""), desc[i][1], (arg_size > 0 ? ">" : ""));
        longest = MAX(longest, curr_size);
    }
    fprintf(stderr, "\n\n");

    fprintf(stderr, "Flags :\n");
    for (size_t i = 0; i < nb_flags; i++) {
        fprintf(stderr, "-%c, --%s", longopts[i].val, longopts[i].name);
        for (size_t j = 0; j < longest - strlen(longopts[i].name); j++) {
            fprintf(stderr, " ");
        }
        fprintf(stderr, "   %s\n", desc[i][0]);
    }
}

// ----------------------------------------------------- //

int main(int argc, char **argv) {
    // int listenfd, connfd, port;
    int listenfd, connfd;
    size_t NB_PROC = 5;
    socklen_t clientlen;
    struct sockaddr_in clientaddr;
    char client_ip_string[INET_ADDRSTRLEN];
    char client_hostname[MAX_NAME_LEN];

    // if (argc < 2)
    // {
    //     usage(argv[0]);
    //     exit(0);
    // }

    Signal(SIGINT, SIGINT_hdlr);

    int opt;
    while ((opt = getopt_long(argc, argv, "hp:", longopts, NULL)) != -1) {
        switch (opt) {
            case 'h':
                usage(argv[0]);
                exit(0);
            case 'p':
                NB_PROC = atoi(optarg);
                break;
            default:
                usage(argv[0]);
                exit(1);
                break;
        }
    }

    Mkdir(SERVER_STORAGE_DIR);

    clientlen = (socklen_t) sizeof(clientaddr);

    listenfd = Open_listenfd(PORT_ECOUTE_SERVEUR);
    LOG_INFO("Launching server on port '%d' with '%ld' worker process\n", PORT_ECOUTE_SERVEUR, NB_PROC);
    for (size_t i = 0; i < NB_PROC; i++) {
        if (Fork() == 0) {
            while (1) {
                connfd = Accept(listenfd, (SA *) &clientaddr, &clientlen);

                /* determine the name of the client */
                Getnameinfo((SA *) &clientaddr, clientlen, client_hostname, MAX_NAME_LEN, 0, 0, 0);

                /* determine the textual representation of the client's IP address */
                Inet_ntop(AF_INET, &clientaddr.sin_addr, client_ip_string, INET_ADDRSTRLEN);

                printf("server connected to %s (%s)\n", client_hostname, client_ip_string);

                request_t req = {0};

                size_t n = 0;
                while ((n = read_request(connfd, &req)) > 0) {
                    debug("Lu %ld octets\n", n);

                    do_debug(if (n > 0) print_request(&req));
                    if (treat_request(connfd, &req) == 1) {
                        // requête BYE
                        break;
                    }
                }
                // echo(connfd);
                Close(connfd);
            }
            exit(0);
        }
    }
    while (waitpid(-1, NULL, 0) > 0 && errno != ECHILD)
        ;
}
