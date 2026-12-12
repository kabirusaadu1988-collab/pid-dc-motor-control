#====================================================
# script d'exemple pour l'acces aux donnees du moteur
# depuis la zone de memoire partagee
#----------------------------------------------------
# sample code for accessing the DC motor's shared
# data
#____________________________________________________
# Jacques BOONAERT-LEPERS janvier 2026
#====================================================
import os
import mmap
import sys
import struct   # pour l'echange avec les structures en C
#.....................................
# constantes de l'application
#------------------------------------
# application's so-called "constants" 
#.....................................
szSHARED_MEM_PREFIX = "/run/shm"          # pseudo repertoire permettant d'acceder aux
                                          # zones de memoire partagees
                                          #-------------------------------------------
                                          # system folder showing the different shared
                                          # memory areas shared by the system
szDC_MOTOR_DATA     = "DC_MOTOR_DATA"     # nom de la zone partagee contenant les donnees
                                          # du moteur
                                          #----------------------------------------------
                                          # named of the shared memory we used to exchange
                                          # data with the DC motor simulator
szPath2SharedData = szSHARED_MEM_PREFIX + '/' + szDC_MOTOR_DATA
#.......................................
# tentative d'acces a la zone partagee :
#....................................... 
try:
    stat = os.stat(szPath2SharedData)                   # histoire de recuperer la bonne taille / provides the size of the shared memory area (in bytes)
    size = stat.st_size
    fd = os.open(szPath2SharedData, os.O_RDWR)          # on ouvre le "pseudo fichier" / access the shared memory area as a (fake) file
    mapping = mmap.mmap(fd, size, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE) 
                                                        # projection memoire  / "project" or map the file to the process memory
except:
    print("ERREUR : impossible d acceder a la zone partagee " + szPath2SharedData )
    print("ERROR : cannot access the shared memory area named" + szPath2SharedData)
    sys.exit(-1)
#.............................................................................
# a partir de la, on essaie de retrouver ses billes telles que le programme en 
# C les a organisees dans une structure, a savoir : 
#-----------------------------------------------------------------------------
# from this point, we try to get the stuff as organized by the C program running
# the simulation, that is a C structure built as follows :
# typedef struct DCMotorData
# {
#	double u;		/* ->tension d'induit          */
#	double theta;	/* ->position angulaire        */
#	double w;		/* ->vitesse angulaire         */
#	double i;		/* ->intensite                 */
#	double R;		/* ->resistance d'induit       */
#	double L;		/* ->inductance d'induit       */
#	double Ke;		/* ->constante electrique      */
#	double Km;		/* ->constant mecanique        */
#	double f;		/* ->coeff de frottements      */
#	double J;		/* ->inertie totale            */
#	double Te;		/* ->periode d'echantillonnage */
#} DCMotorData, *LPDCMotorData;
# qui ne correspond finalement qu'a une suite de double / that is finally just an area of double values
#.............................................................................
# la chaine passee en premier argument a la methode unpack
# decrit tout simplement la succession des types de donnees, dans
# l'ordre, composant la structure en C
# (voir les details dans https://docs.python.org/3/library/struct.html)
#-----------------------------------------------------------------------------
# the string passed to the unpack() method is only a description of the data types of 
# the structure's members, ordered from the start of the strucure in memory ( the 'd'
# character stands for 'double'
# (see details @ https://docs.python.org/3/library/struct.html)
motorData = struct.unpack("ddddddddddd", mapping[:])
szInfo =  ' *tension induit     = ' + str(motorData[0] ) + ' V\n'
szInfo += ' *position angulaire = ' + str(motorData[1] ) + ' rad\n'
szInfo += ' *vitesse  angulaire = ' + str(motorData[2] ) + ' rad/s\n'
szInfo += ' *courant d induit   = ' + str(motorData[3] ) + ' A\n' 
print(szInfo)
# voyons voir : ...(lecture) / let's check (reading)
print(format(motorData))
# on modifie la valeur de la commande (c'est la premiere valeur du tuple)
#-------------------------------------------------------------------------
# here we change the value of the command applied to the DC motor (it's 
# the first value within the structure)
lData = list(motorData)
lData[0] = eval(sys.argv[1])
struct.pack_into("d",mapping, 0, lData[0] )
# on rompt l'acces a la zone :  / we close the access to the shared area before we leave:
os.close(fd)