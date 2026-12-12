#==============================================================================
# ce fichier est un exemple d'utilisation des signaux (SIG_ALRM en particulier)
# avec un script Python pour tenter de cadencer une tache cyclique
# (c'est beaucoup plus deterministe quand c est ecrit en C)
# ATTENTION : ce mecanisme n'est a priori supporte que par Linux
#-------------------------------------------------------------------------------
# sample code using the system concept of (cyclic) alarm through SIG_ALRM to
# schedule the periodic activity of a portion if Python code (the function named
# 'signal_handler()').
# Jacques BOONAERT-LEPERS janvier 2026
#===============================================================================
import os
import signal
import time
# parametres
dbInterval = 0.5    # interval d'expiration du timer en s 
# globales
global iHH
global iMM
global iSS
global iDD
#&&&&&&&&&&&&&&&&&&&&&&&
# routine d'interception
#-----------------------
# interception routine
# also named 'signal 
# handler' (the actual
# name can be anything you
# want. The names of the 
# parameters must be kept
# unchanged.
#&&&&&&&&&&&&&&&&&&&&&&&
def signal_handler(signum, frame):
    global iHH
    global iMM
    global iSS
    global iDD
    iDD += 1
    if iDD > 99:
        iDD = 0
        iSS += 1
        if iSS > 59:
            iSS = 0
            iMM += 1
            if iMM > 59:
                iMM = 0
                iHH += 1
                if iHH > 23:
                    iHH = 0
####################
# point d entree
#---------------
# script entry point
####################
iDD = 0
iSS = 0
iMM = 0
iHH = 0
signal.signal(signal.SIGALRM, signal_handler)
time.sleep(1)
signal.setitimer(signal.ITIMER_REAL, 0.01, 0.01)

while True:
    signal.pause()
    szTime = str(iHH) + ':' + str(iMM) + ':' + str(iSS) + ':' + str(iDD)
    print(szTime)
