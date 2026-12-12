/*==============================================================*/
/* definition des types de donnees associes a la simulation de  */
/* controle moteur                                              */
/*______________________________________________________________*/
/* jan. 26  : ajout de la donnees membre "alpha" a la structure */
/*            RegPIDData - J. BOONAERT-LEPERS                   */
/*==============================================================*/
#if !defined(_DCMOTORTYPES)
#define _DCMOTORTYPES
typedef struct DCMotorData
{
	double u;		/* ->tension d'induit          */
	double theta;	/* ->position angulaire        */
	double w;		/* ->vitesse angulaire         */
	double i;		/* ->intensite                 */
	double R;		/* ->resistance d'induit       */
	double L;		/* ->inductance d'induit       */
	double Ke;		/* ->constante electrique      */
	double Km;		/* ->constant mecanique        */
	double f;		/* ->coeff de frottements      */
	double J;		/* ->inertie totale            */
	double Te;		/* ->periode d'echantillonnage */
} DCMotorData, *LPDCMotorData;

typedef struct RegPIDData
{
	double wc;	/* ->vitesse de consigne       */
	double K;	/* ->action prop.              */
	double ti;	/* ->temps d'integration       */
	double td;	/* ->action derivee            */
	double Te;	/* ->periode d'echantillonnage */
} RegPIDData, *LPRegPIDData;
#endif

