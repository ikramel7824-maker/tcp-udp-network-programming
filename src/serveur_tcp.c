#include <stdio.h>      /* printf, perror */
#include <stdlib.h>     /* exit, EXIT_FAILURE */
#include <string.h>     /* memset, strlen */
#include <unistd.h>     /* close, read, write */
#include <sys/types.h>  /* types systèmes */
#include <sys/socket.h> /* socket, bind, listen, accept, setsockopt */
#include <netinet/in.h> /* sockaddr_in */
#include <arpa/inet.h>  /* inet_ntoa, ntohs */

#define PORT 9600
#define SIZE 100

/*
 * Serveur TCP
 * -----------
 * Communication orientée connexion (TCP).
 * Étapes principales (cf. Figure TCP du poly) :
 * 1) socket()  : création de la socket
 * 2) bind()    : association au port local (9600)
 * 3) listen()  : mise en écoute
 * 4) accept()  : acceptation d'un client (création d'une socket de dialogue)
 * 5) read()    : réception du message
 * 6) write()   : (optionnel) renvoi au client (echo)
 * 7) close()   : fermeture des sockets
 */

int main(void) {

    int sockfd;                         /* Socket d'écoute du serveur */
    int newsockfd;                      /* Socket de dialogue (1 client) */
    struct sockaddr_in serv_addr;       /* Adresse locale du serveur */
    struct sockaddr_in cli_addr;        /* Adresse du client */
    socklen_t cli_len;                  /* Taille de l'adresse client */
    char buffer[SIZE];                  /* Buffer pour réception/envoi */

    /* -------------------------------------------------------------- */
    /* Création de la socket TCP du serveur                            */
    /* AF_INET : IPv4, SOCK_STREAM : TCP                               */
    /* -------------------------------------------------------------- */
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Erreur socket");
        exit(EXIT_FAILURE);
    }

    /* -------------------------------------------------------------- */
    /* Option SO_REUSEADDR                                             */
    /* Permet de relancer le serveur immédiatement sans attendre       */
    /* la libération complète du port (évite "Address already in use") */
    /* -------------------------------------------------------------- */
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Erreur setsockopt");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* -------------------------------------------------------------- */
    /* Initialisation de l'adresse locale du serveur                    */
    /* INADDR_ANY : écoute sur toutes les interfaces                   */
    /* -------------------------------------------------------------- */
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(PORT);

    /* -------------------------------------------------------------- */
    /* Liaison de la socket au port local (bind)                       */
    /* -------------------------------------------------------------- */
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Erreur bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    /* -------------------------------------------------------------- */
    /* Mise en écoute : file d'attente de connexions                   */
    /* -------------------------------------------------------------- */
    if (listen(sockfd, 5) < 0) {
        perror("Erreur listen");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Serveur TCP en écoute sur le port %d...\n", PORT);

    /* -------------------------------------------------------------- */
    /* Boucle principale : le serveur accepte des clients à la suite   */
    /* -------------------------------------------------------------- */
    while (1) {

        cli_len = sizeof(cli_addr);

        /* Acceptation d'une connexion entrante */
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &cli_len);
        if (newsockfd < 0) {
            perror("Erreur accept");
            continue; /* on ne stoppe pas le serveur */
        }

        /* Affichage des informations du client */
        printf("Connexion de %s:%d\n",
               inet_ntoa(cli_addr.sin_addr),
               ntohs(cli_addr.sin_port));

        /* ---------------------------------------------------------- */
        /* Lecture du message envoyé par le client                     */
        /* Attention : read() renvoie le nombre d'octets lus           */
        /* ---------------------------------------------------------- */
        memset(buffer, 0, sizeof(buffer));
   /* Structure reçue */
typedef struct {
    uint32_t typing_ms;
    char msg[SIZE];
} request_t;

request_t req;
memset(&req, 0, sizeof(req));

/* Lire exactement sizeof(req) octets (TCP peut fragmenter) */
size_t got = 0;
char *p = (char*)&req;
while (got < sizeof(req)) {
    ssize_t r = read(newsockfd, p + got, sizeof(req) - got);
    if (r <= 0) { perror("Erreur read"); break; }
    got += (size_t)r;
}
if (got < sizeof(req)) { close(newsockfd); continue; }

req.msg[SIZE - 1] = '\0';

/* Affichage message + temps de saisie */
printf("Message reçu : \"%s\" (temps de saisie: %u ms)\n",
       req.msg, (unsigned)ntohl(req.typing_ms));

/* Echo : renvoyer la même structure */
size_t sent = 0;
const char *q = (const char*)&req;
while (sent < sizeof(req)) {
    ssize_t w = write(newsockfd, q + sent, sizeof(req) - sent);
    if (w < 0) { perror("Erreur write"); break; }
    sent += (size_t)w;
}


        /* Fermeture de la socket de dialogue */
        close(newsockfd);
        printf("Client déconnecté.\n");
    }

    /* Jamais atteint */
    close(sockfd);
    return 0;
}
