#include "comm.h"
#include "csapp.h"
#include "debug.h"
#include "global.h"
#include "log.h"
#include "repartition.h"
#include "server_core.h"
#include "server_handlers.h"

#define DEFAULT_NB_PROC 5

// ----------------------------------------------------- //

struct option serv_longopts[] = {{"help", no_argument, NULL, 'h'},
                                 {"pool-size", required_argument, NULL, 'n'},
                                 {"master", no_argument, NULL, 'm'},
                                 {"slave", required_argument, NULL, 's'},
                                 {"listen", required_argument, NULL, 'l'},
                                 {NULL, 0, NULL, 0}};

char *serv_desc[][2] = {{"print this message", ""},
                        {"choose the number of worker process (default is " xstr(DEFAULT_NB_PROC) ")", "nb-procs"},
                        {"make this server a master server", ""},
                        {"make this server a slave server (takes the master server address)", "address"},
                        {"listen port", "port"},
                        {0, 0}};

size_t serv_nb_flags = (sizeof(serv_longopts) / sizeof(serv_longopts[0])) - 1;

// ----------------------------------------------------- //

bool is_master = false;
bool is_slave  = false;
bool is_normal = true;

int main(int argc, char **argv) {
    // int listenfd, connfd, port;
    int listenfd, connfd, repfd;
    size_t NB_PROC        = DEFAULT_NB_PROC;
    int cli_port          = PORT_ECOUTE_SERVEUR;
    int slave_listen_port = PORT_ECOUTE_SLAVES;
    int slave_port;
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

    Signal(SIGPIPE, SIG_IGN);
    Signal(SIGINT, SIGINT_hdlr);

    int opt;
    while ((opt = getopt_long(argc, argv, "hp:ms:l:", serv_longopts, NULL)) != -1) {
        switch (opt) {
            case 'h':
                usage(argv[0], serv_nb_flags, serv_longopts, (char ***) serv_desc);
                exit(0);
            case 'n':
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
                is_slave        = true;
                break;
            case 'l':
                cli_port = atoi(optarg);
                break;
            default:
                usage(argv[0], serv_nb_flags, serv_longopts, (char ***) serv_desc);
                exit(1);
                break;
        }
    }
    is_normal = (!is_master && !is_slave);

    Mkdir(SERVER_STORAGE_DIR);

    clientlen = (socklen_t) sizeof(clientaddr);

    listenfd = Open_listenfd(cli_port);

    char *state = (is_normal) ? "normal" : (is_master) ? "master" : "slave";

    LOG_INFO("Launching server on port '%d' with '%ld' worker process\n", cli_port, NB_PROC);
    LOG_INFO("Server is %s\n", state);
    for (size_t i = 0; i < NB_PROC; i++) {
        if (Fork() == 0) {
            while (1) {
                connfd = accept(listenfd, (SA *) &clientaddr, &clientlen);
                if (connfd == -1) {
                    continue;
                }
                debug("PID:%d (client talker) as awaken\n", getpid());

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
                    if (treat_request(connfd, &req, is_master) == 1) {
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
    Close(listenfd);

    if (is_master) {
        LOG_INFO("Opening communication processes for %d slaves\n", NB_SLAVES);
        repfd = Open_listenfd(slave_listen_port);
        // while (1) {
        //     // connfd = accept4(listenfd, (SA *) &clientaddr, &clientlen, SOCK_NONBLOCK);
        //     for (size_t i = 0; i < get_nb_slaves(); i++) {
        //     }
        // }

        for (int i = 0; i < NB_SLAVES; i++) {
            if (Fork() == 0) {
                while (1) {

                    connfd = accept(repfd, (SA *) &clientaddr, &clientlen);

                    if (connfd == -1) {
                        continue;
                    }
                    debug("PID:%d (slave talker) as awaken\n", getpid());

                    /* determine the name of the client */
                    Getnameinfo((SA *) &clientaddr, clientlen, client_hostname, MAX_NAME_LEN, 0, 0, 0);

                    read_addr(connfd, client_hostname, &slave_port);
                    LOG_INFO("client registered at address %s:%d\n", client_hostname, slave_port);

                    add_slave(i, client_hostname, slave_port);

                    /* determine the textual representation of the client's IP address */
                    Inet_ntop(AF_INET, &clientaddr.sin_addr, client_ip_string, INET_ADDRSTRLEN);

                    printf("master connected to slave %s (%s)\n", client_hostname, client_ip_string);

                    // sleep(2);
                    while (1)
                        ;
                    printf("fini\n");
                    remove_slave(i);

                    Close(connfd);
                }
            }
        }
    } else if (is_slave) {
        LOG_INFO("Attempting connection to master as slave\n");
        repfd                = Open_clientfd(master_hostname, slave_listen_port);
        char *slave_hostname = "localhost";
        LOG_INFO("client registered at address %s:%d\n", slave_hostname, cli_port);
        send_addr(repfd, slave_hostname, cli_port);
    }

    while (waitpid(-1, NULL, 0) > 0 && errno != ECHILD)
        ;
}
