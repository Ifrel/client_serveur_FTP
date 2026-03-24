#include "server_handlers.h"

void SIGINT_hdlr(int sig) {
    (void) sig;
    Kill(-getpgrp(), SIGINT);
    exit(0); // comme on envoie un SIGINT au groupe, tout processus fils qui reçoit un SIGINT envoie un SIGINT au groupe ... -> récursion infinie
}

void SIGCHLD_hdlr(int sig) {
    (void) sig;
}
