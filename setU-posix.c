/*==================================================*/
/* utilitaire de modification du signal de commande */
/* pour le simulateur de moteur a courant continu   */
/*==================================================*/
/* Jacques BOONAERT-LEPERS janvier 2026             */
/*__________________________________________________*/
/* jan. 26 : utilisation des memoire partagees      */
/*           style posix                            */
/*==================================================*/
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/time.h> 
#include <sys/mman.h>

#include "DCMotorTypes.h"

#define NB_ARGS				2			/* ->nombre de chaines de caracteres requises dans la   */
										/*   ligne de commande                                  */
#define STR_LEN				64			/* ->taille des chaines de caracteres 					*/
#define NON_ZERO_VALUE		8			/* ->une valeur non nulle pour la generation de la clef */
/* nom de la zone partagee */
#define DC_MOTOR_DATA		"DC_MOTOR_DATA"
/*....................*/
/* variables globales */
/*....................*/
DCMotorData		*dcmd;					/* ->structure de donnees associee au moteur 			*/
/*............*/
/* prototypes */
/*............*/
void usage(char *);						/* ->aide de ce programme              */
/*&&&&&&&&&&&&&&&&&&&&&&*/
/* aide de ce programme */
/*&&&&&&&&&&&&&&&&&&&&&&*/
void usage(char *szPgmName)
{
	/*.......*/
	/* check */
	/*.......*/
	if (szPgmName == NULL)
	{
		exit(-1);
	};
	/*.....................*/
	/* affichage de l'aide */
	/*.....................*/
	printf("%s <u>\n", szPgmName);
	printf("\tu : tension d'alimentation du moteur (en V)\n");
}
/*###################################*/
/* programme principal :             */
/* si on a exactement argc == 1      */
/* on utilise les valeurs par defaut */
/*###################################*/
int main(int argc, char *argv[])
{
	/*___________________________________________________________________________*/
    #if !defined(POSIX_STYLE)
	key_t shm_key;					/* ->clef sur la zone partagee               */
    char  cmd[STR_LEN];				/* ->pour les commandes via "system()"       */
    #endif
    /*___________________________________________________________________________*/
	int   	shm_id;					/* ->ID de la zone partagee                  */
	int   	count = 0;				/* ->compteur pour affichage                 */
	double 	u;						/* ->valeur a appliquer a la commande        */
	/*.......*/
	/* check */
	/*.......*/
	if ((argc != 1) &&
		(argc != NB_ARGS))
	{
		usage(argv[0]);
		return(0);
	};
	/* TODO : (1) creation de la zone partagee       */
	/*        (2) initialisation de dcmd sur la zone */
	/*        (3) RAZ du contenu                     */
	/* on commence par creer un fichier */
	/* vide de meme nom que la zone :   */
    /*________________________________________________________________________________*/
    #if !defined(POSIX_STYLE)
	sprintf(cmd, "touch %s", DC_MOTOR_DATA);
	system(cmd);
	/* on peut maintenant construire la clef : */
	if ((shm_key = ftok(DC_MOTOR_DATA, (int)(NON_ZERO_VALUE))) < 0)
	{
		fprintf(stderr, "ERREUR : appel a ftok() depuis main()...\n");
		fprintf(stderr, "         code d'erreur = %d (%s)\n", errno, strerror( errno));
		exit(errno);
	};
	/* pour ensuite construire la zone partagee */
	if ((shm_id = shmget(shm_key, (size_t)(sizeof(DCMotorData)), IPC_CREAT )) < 0)
	{
		fprintf(stderr, "ERREUR : appel a shmget() depuis main()...\n");
		fprintf(stderr, "         code d'erreur = %d\n", errno);
		exit(errno);
	};
	/* et enfin obtenir un pointeur sur celle-ci : */
	if ((dcmd = (DCMotorData *)(shmat(shm_id, NULL, 0))) == NULL)
	{
		fprintf(stderr, "ERREUR : appel a shmat() depuis main()...\n");
		fprintf(stderr, "         code d'erreur = %d (%s)\n", errno, strerror( errno));
		/* destruction de la zone */
		shmctl(shm_id, IPC_RMID, NULL);
		exit(errno);
	};
    #else
    /* creation de la zone partagee (POSIX) */
    if( (shm_id = shm_open(DC_MOTOR_DATA, O_RDWR | O_CREAT, 0600)) < 0 )
    {
        fprintf(stderr, "ERREUR : main() ---> appel a shm_open()\n");
		fprintf(stderr, "         code d'erreur = %d (%s)\n", errno, (char *)(strerror( errno)));
		exit(errno);
    };
    /* ajustement de la taile (POSIX) */
    if( (ftruncate(shm_id, sizeof(DCMotorData))) < 0 )
    {
        fprintf(stderr, "ERREUR : main() ---> appel a ftruncate()\n");
		fprintf(stderr, "         code d'erreur = %d (%s)\n", errno, (char *)(strerror( errno)));
		exit(errno);
    };
    /* projection memoire (POSIX) */
    if((dcmd = (LPDCMotorData)mmap( NULL, 
                                    sizeof(DCMotorData),
                                    PROT_READ | PROT_WRITE,
                                    MAP_SHARED,
                                    shm_id,
                                    0                          )) == NULL )
    {
        fprintf(stderr, "ERREUR : main() ---> appel a mmap()\n");
		fprintf(stderr, "         code d'erreur = %d (%s)\n", errno, (char *)(strerror( errno)));
		exit(errno);
    };
    #endif
    /*___________________________________________________________________________________________*/
	/*..........................................*/
	/* recuperation de la valeur de la commande */
	/*..........................................*/
	if( sscanf(argv[1],"%lf", &u) == 0 )
	{
		fprintf(stderr, "ERREUR : main() ---> l' argument de la ligne de commande doit\n");
		fprintf(stderr, "         etre un reel.\n");
		usage(argv[0]);
		exit(0);
	};
	/*............................*/
	/* affectation de la commande */
	/*............................*/
	dcmd->u  = u;
	/*................................*/
	/* fermeture de l'acces a la zone */
	/*................................*/
	close( shm_id );
	return(0);
}