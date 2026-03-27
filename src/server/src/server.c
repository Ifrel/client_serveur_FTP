#include "comm.h"
#include "debug.h"
#include "global.h"
#include "server_core.h"
#include "server_handlers.h"

#include <bits/getopt_core.h>
#include <getopt.h>
#include <stdbool.h>
#include <stddef.h>

#define DEFAULT_NB_PROC 5

// ----------------------------------------------------- //

struct option serv_longopts[] = {{"help", no_argument, NULL, 'h'},
                                 {"pool-size", required_argument, NULL, 'p'},
                                 {"master", no_argument, NULL, 'm'},
                                 {"slave", required_argument, NULL, 's'},
                                 {NULL, 0, NULL, 0}};

char *serv_desc[][2] = {{"print this message", ""},
                        {"choose the number of worker process (default is " xstr(DEFAULT_NB_PROC) ")", "nb-procs"},
                        {"make this server a master server", ""},
                        {"make this server a slave server (takes the master server address)", "address"},
                        {0, 0}};

size_t serv_nb_flags = (sizeof(serv_longopts) / sizeof(serv_longopts[0])) - 1;

// ----------------------------------------------------- //

bool is_master = false;
bool is_slave  = false;

int main(int argc, char **argv) {
    // int listenfd, connfd, port;
    int listenfd, connfd;
    size_t NB_PROC = DEFAULT_NB_PROC;
    char *master_hostname;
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
    while ((opt = getopt_long(argc, argv, "hp:ms:", serv_longopts, NULL)) != -1) {
        switch (opt) {
            case 'h':
                usage(argv[0], serv_nb_flags, serv_longopts, (char ***) serv_desc);
                exit(0);
            case 'p':
                NB_PROC = atoi(optarg);
                break;
            case 'm':
                if (is_slave) {
                    print_err("Server is already slave, it cannot be master\n");
                    exit(1);
                }
                is_master = true;
                break;
            case 's':
                if (is_master) {
                    print_err("Server is already master, it cannot be slave\n");
                    exit(1);
                }
                // TODO: avec ./server -s -m, -m passe pour l'argument de s, pas très bien
                master_hostname = strdup(optarg);
                (void)master_hostname;
                is_slave = true;
                break;
            default:
                usage(argv[0], serv_nb_flags, serv_longopts, (char ***) serv_desc);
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
                connfd = accept(listenfd, (SA *) &clientaddr, &clientlen);
                if (connfd == -1) {
                  continue;
                }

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
