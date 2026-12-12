/*================================================*/
/* fichier de simulation pour la moteur a courant */
/* continu                                        */
/*================================================*/
/* Jacques BOONAERT-LEPERS janvier 2026           */
/*________________________________________________*/
/* jan. 26 : utilisation des memoire partagees    */
/*           style posix                          */
/*================================================*/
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

#define NB_ARGS				8
#define STR_LEN				64			/* ->taille des chaines de caracteres */
#define NON_ZERO_VALUE		8			/* ->une valeur non nulle pour la generation de la clef */
/*........................................*/
/* constantes pour les valeurs par defaut */
/*........................................*/
#define DEFAULT_R			18.18           //1.8
#define DEFAULT_L			12.5e-3
#define DEFAULT_KE			0.006
#define DEFAULT_KM			0.033           //0.04
#define DEFAULT_J			30e-7
#define DEFAULT_F			1e-3
#define DEFAULT_TE			0.005
/* nom de la zone partagee */
#define DC_MOTOR_DATA		"DC_MOTOR_DATA"
/*....................*/
/* variables globales */
/*....................*/
int				GoOn = 1;	/* ->controle d'execution du programme */
DCMotorData		*dcmd;		/* ->structure de donnees associee au moteur */
/*............*/
/* prototypes */
/*............*/
void usage(char *);					/* ->aide de ce programme              */
int DCMotorUpdate(DCMotorData *);	/* ->mise a jour de l'etat du moteur   */
void signal_handler(int);			/* ->gestionnaire de l'alarme cyclique */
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
	printf("%s <R> <L> <Ke> <f> <Km> <J> <Te>\n", szPgmName);
	printf("\tR  : resistance d'induit\n");
	printf("\tL  : inductance de l'induit\n");
	printf("\tKe : constante electrique\n");
	printf("\tf  : coeff. de frottements visqueux\n");
	printf("\tKm : constante moteur\n");
	printf("\tJ  : inertie totale\n");
	printf("\tTe : periode d'echantillonnage\n");
	printf("%s \n", szPgmName);
	printf("\tlance le programme avec les valeurs par defaut\n");
}
/*&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&*/
/* mise a jour de l'etat du moteur */
/*&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&*/
int DCMotorUpdate(DCMotorData *ms)
{
	double a0e;		/* ->pour la recurrence partie electrique     */
	double b0e;		/* ->pour la recurrence partie electrique     */
	double a0m;		/* ->pour la recurrence partie mecanique      */
	double b0m;		/* ->pour la recurrence partie mecanique      */
	double tau_e;	/* ->constante de temps electrique            */
	double tau_m;	/* ->constante de temps mecanique             */
	double i1;		/* ->nouvelle valeur du courant               */
	double w1;		/* ->nouvelle valeur de la vitesse            */
    double theta1;  /* ->nouvelle valeur de la position angulaire */
	/*.......*/
	/* check */
	/*.......*/
	if (ms == NULL)
	{
		fprintf(stderr, "ERREUR : DCMotorUpdate() ---> pointeur NULL passe en argument\n");
		return(-1);
	};
	/*...........................................*/
	/* initialisation                            */
	/* (refaite a chaque fois pour permettre une */
	/* mise a jour des parametres )              */
	/*...........................................*/
	tau_e = ms->L / ms->R;
	tau_m = ms->J / ms->f;
	a0e = exp( -ms->Te / tau_e);
	b0e = (1.0 - a0e) / ms->R;
	a0m = exp(-ms->Te / tau_m);
	b0m = (ms->Km / ms->f) * (1.0 - a0m);
	/*.......................*/
	/* mise a jour de l'etat */
	/*.......................*/
	i1 = a0e * ms->i + b0e * (ms->u - ms->Ke * ms->w);
	w1 = a0m * ms->w + b0m * ms->i;
    theta1 = ms->theta + w1 * ms->Te;

	ms->i     = i1;
	ms->w     = w1;
    ms->theta = theta1;
}
/*&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&*/
/* gestionnaire de l'alarme cyclique :  */
/* met a jour l'etat du moteur a chaque */
/* occurrence                           */
/*&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&*/
void signal_handler(int signal)
{
	if (signal == SIGALRM)
	{
		DCMotorUpdate(dcmd);
	};
}
/*###################################*/
/* programme principal :             */
/* si on a exactement argc == 1      */
/* on utilise les valeurs par defaut */
/*###################################*/
int main(int argc, char *argv[])
{
	
	struct sigaction	sa,			/* ->configuration de la gestion de l'alarme */
						sa_old;		/* ->ancienne config de gestion d'alarme     */
	sigset_t            blocked;	/* ->liste des signaux bloques               */
	struct itimerval	period;		/* ->periode de l'alarme cyclique            */
    /*___________________________________________________________________________*/
    #if !defined(POSIX_STYLE)
	key_t shm_key;					/* ->clef sur la zone partagee               */
    char  cmd[STR_LEN];				/* ->pour les commandes via "system()"       */
    #endif
    /*___________________________________________________________________________*/
	int   shm_id;					/* ->ID de la zone partagee                  */
	int   count = 0;				/* ->compteur pour affichage                 */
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
	/* RAZ de la zone */
	memset(dcmd, 0, sizeof(DCMotorData));
	if (argc == 1)
	{
		/* TODO : mise a jour de dcmd avec les valeurs par defaut */
		dcmd->R  = DEFAULT_R;
		dcmd->L  = DEFAULT_L;
		dcmd->Ke = DEFAULT_KE;
		dcmd->J = DEFAULT_J;
		dcmd->f = DEFAULT_F;
		dcmd->Te = DEFAULT_TE;
		dcmd->Km = DEFAULT_KM;
		period.it_interval.tv_sec = (int)(DEFAULT_TE);
		period.it_interval.tv_usec = (DEFAULT_TE - (double)((int)(DEFAULT_TE))) * 1e6;
		period.it_value.tv_sec = (int)(DEFAULT_TE);
		period.it_value.tv_usec = (DEFAULT_TE - (double)((int)(DEFAULT_TE))) * 1e6;
	}
	else
	{
		/* recuperation des valeurs depuis l'invite de commande */
		sscanf(argv[1], "%lf", &(dcmd->R) );
		sscanf(argv[2], "%lf", &(dcmd->L));
		sscanf(argv[3], "%lf", &(dcmd->Ke));
		sscanf(argv[4], "%lf", &(dcmd->f));
		sscanf(argv[5], "%lf", &(dcmd->Km));
		sscanf(argv[6], "%lf", &(dcmd->J));
		sscanf(argv[7], "%lf", &(dcmd->Te)); 
		period.it_interval.tv_sec = (int)(dcmd->Te);
		period.it_interval.tv_usec = (dcmd->Te - (double)((int)(dcmd->Te))) * 1e6;
		period.it_value.tv_sec = (int)(dcmd->Te);
		period.it_value.tv_usec = (dcmd->Te - (double)((int)(dcmd->Te))) * 1e6;

	};
	/*.........................................*/
	/* initialisation du gestionnaire d'alarme */
	/*.........................................*/
	memset(&sa, 0, sizeof(struct sigaction));
	sigemptyset(&blocked);
	sa.sa_handler = signal_handler;
	sa.sa_mask = blocked;
	/* installation du gestionnaire de signal */
	sigaction(SIGALRM, &sa, NULL);
	/* TODO : on voudrait quitter "proprement le programme a reception de SIGUSR1 */
	/*.......................*/
	/* demarrage de l'alarme */
	/*.......................*/
	setitimer(ITIMER_REAL, &period, NULL);
	/*............................................*/
	/* on ne fait desormais plus rien d'autre que */
	/* d'attendre les signaux                     */
	/*............................................*/
	do
	{
		pause();
		if ((count % 10) == 0)
		{
			printf("i = %lfA\t w = %lf rad/s \ttheta = %lf rad\n", dcmd->i, dcmd->w, dcmd->theta);
			count = 0;
		};
		count++;
	} 
	while (GoOn);

	return(0);
}