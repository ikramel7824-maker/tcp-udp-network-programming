#include <stdio.h>      /* printf, perror */
#include <stdlib.h>     /* exit, EXIT_FAILURE */
#include <string.h>     /* memset, strlen */
#include <unistd.h>     /* close */
#include <sys/types.h>  /* types systèmes */
#include <sys/socket.h> /* socket, bind, recvfrom, sendto */
#include <netinet/in.h> /* sockaddr_in */
#include <arpa/inet.h>  /* inet_ntoa */

/*
 * Serveur UDP
 * ------------
 * Ce programme met en œuvre une communication orientée datagrammes (UDP).
 * Le serveur crée une socket UDP, l'associe à un port local (9600),
 * puis attend des messages envoyés par des clients.
 * À chaque message reçu, le serveur affiche la chaîne ainsi que
 * l'adresse IP et le port du client, puis envoie un accusé de réception.
 */

#define PORT 9600       /* Port d'écoute du serveur */
#define SIZE 100        /* Taille maximale du message */

int main(void) {

    int sockfd;                         /* Descripteur de la socket UDP */
    struct sockaddr_in serv_addr;       /* Adresse locale du serveur */
    struct sockaddr_in cli_addr;        /* Adresse du client */
    char buffer[SIZE];                  /* Buffer de réception */
    socklen_t cli_len;                  /* Taille de l'adresse client */

    /* ------------------------------------------------------------------ */
    /* Création de la socket UDP                                           */
    /* AF_INET  : famille IPv4                                             */
    /* SOCK_DGRAM : communication orientée datagrammes (UDP)               */
    /* ------------------------------------------------------------------ */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Erreur socket");
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Option SO_REUSEADDR                                                 */
    /* Permet de relancer le serveur immédiatement sans attendre           */
    /* la libération du port (évite l'erreur "Address already in use")      */
    /* ------------------------------------------------------------------ */
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0) {
        perror("Erreur setsockopt");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* ------------------------------------------------------------------ */
    /* Initialisation de l'adresse locale du serveur                        */
    /* INADDR_ANY : écoute sur toutes les interfaces réseau                 */
    /* ------------------------------------------------------------------ */
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(PORT);

    /* ------------------------------------------------------------------ */
    /* Association de la socket au port local (bind)                        */
    /* ------------------------------------------------------------------ */
    if (bind(sockfd, (struct sockaddr*)&serv_addr,
             sizeof(serv_addr)) < 0) {
        perror("Erreur bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Serveur UDP en écoute sur le port %d...\n", PORT);

    /* ------------------------------------------------------------------ */
    /* Boucle principale du serveur                                        */
    /* Le serveur reste actif et peut traiter plusieurs messages            */
    /* ------------------------------------------------------------------ */
    while (1) {

        memset(&cli_addr, 0, sizeof(cli_addr));
        memset(buffer, 0, sizeof(buffer));
        cli_len = sizeof(cli_addr);

        /* -------------------------------------------------------------- */
        /* Réception d'un datagramme envoyé par un client                  */
        /* recvfrom permet de récupérer aussi l'adresse du client          */
        /* -------------------------------------------------------------- */
        ssize_t n = recvfrom(sockfd, buffer, SIZE - 1, 0,
                             (struct sockaddr*)&cli_addr, &cli_len);
        if (n < 0) {
            perror("Erreur recvfrom");
            continue;   /* on ne stoppe pas le serveur */
        }

        /* Ajout du caractère de fin de chaîne */
        buffer[n] = '\0';

        /* -------------------------------------------------------------- */
        /* Affichage du message reçu et des informations du client         */
        /* -------------------------------------------------------------- */
        printf("Reçu de %s:%d -> %s\n",
               inet_ntoa(cli_addr.sin_addr),
               ntohs(cli_addr.sin_port),
               buffer);

        /* -------------------------------------------------------------- */
        /* Envoi d'un accusé de réception au client (ACK)                  */
        /* -------------------------------------------------------------- */
        const char *ack = "ACK";
        if (sendto(sockfd, ack, strlen(ack) + 1, 0,
                   (struct sockaddr*)&cli_addr, cli_len) < 0) {
            perror("Erreur sendto (ACK)");
        }
    }

    /* Fermeture de la socket (normalement jamais atteinte) */
    close(sockfd);
    return 0;
}
