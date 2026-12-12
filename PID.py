#=======================================================
# exemple de mise en oeuvre d'un controleur de type PID 
# obtenu par transformation homographique
#_______________________________________________________
# Jacques BOONAERT-LEPERS janvier 2026
#=======================================================
import math
from matplotlib import pyplot as plt
class PIDCtrl:
    #&&&&&&&&&&&&&
    # constructeur 
    #&&&&&&&&&&&&&
    def __init__(self, k,ti,td,a,Te):
        # parametres du correcteur
        self.k  = k         # gain statique
        self.ti = ti        # temps d'integration
        self.td = td        # temps de recalage
        self.Te = Te        # periode d'echantillonnage
        self.a  = a         # cste de temps pour le filtrage de l'action derivee filtree
        # coefficients de la recurrence (cf cours) :
        self.a2 = Te / (2.0 * ti)
        self.b1 = (2.0*a - Te)/(2.0*a + Te)
        self.b2 = 2.0  * td /(2.0*a + Te)
        # variables internes 
        self.e     = 0.0
        self.u_der = 0.0
        self.u_int = 0.0
        self.u     = 0.0
    #&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
    # mise a jour des coefficients de le recurrence
    #&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
    def update(self, k,ti,td,a,Te):
        self.k = k
        self.ti = ti
        self.td = td
        self.a = a
        self.Te = Te
        self.a2 = Te / (2.0 * ti)
        self.b1 = (2.0*a - Te)/(2.0*a + Te)
        self.b2 = 2.0  * td /(2.0*a + Te)
    #&&&&&&&&&&&&&&&&&&&&&&
    # calcul de la commande
    #&&&&&&&&&&&&&&&&&&&&&&
    def command(self, ecart):
        u_int1 =           self.u_int + self.a2 * (ecart + self.e )
        u_der1 = self.b1 * self.u_der + self.b2 * (ecart - self.e )
        self.u = self.k * ( ecart + u_int1 + u_der1)
        # preparation pour l'iteration suivante
        self.u_der = u_der1
        self.u_int = u_int1
        self.e     = ecart
    #&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
    # calcul de la reponse indicielle theorique sur 
    # n echantillons
    #&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&
    def step( self, n ):
        t = 0.0 
        ystep = []
        for i in range(n):
            y = self.k * (1.0 + t/self.ti +(self.td / self.a)*math.exp(-t/self.a))
            t+= self.Te
            ystep.append(y)
        return ystep
    #@@@@@@@@@@@@@@@@@@@@@@
    # decorator : affichage 
    #@@@@@@@@@@@@@@@@@@@@@@
    def __str__(self):
        szOut  = 'REGULATEUR PID :\n'
        szOut += 'k  = ' + str( self.k  ) + '\n'
        szOut += 'ti = ' + str( self.ti ) + '\n'
        szOut += 'td = ' + str( self.td ) + '\n'
        szOut += 'a  = ' + str( self.a  ) + '\n'
        szOut += 'Te = ' + str( self.Te  ) + '\n'
        szOut += 'a2 = ' + str( self.a2 ) + '\n'
        szOut += 'b1 = ' + str( self.b1 ) + '\n'
        szOut += 'b2 = ' + str( self.b2 ) + '\n'
        return( szOut )
#####################################################
cPID1 = PIDCtrl(1.0, 0.02, 0.13, 0.01, 0.001)
print(cPID1)
t = []
temps = 0.0
yr = []
for i in range(100):
    cPID1.command(1.0)
    yr.append(cPID1.u)
    t.append(temps)
    temps += cPID1.Te
y = cPID1.step(100)
plt.plot(t,yr,label = 'recurrence', color='red')
plt.plot(t,y,label='theorique', color='green')
plt.xlabel('temps (s)')
plt.ylabel('sortie')
plt.title('REPONSE INDICIELLE PID')
plt.legend()
plt.savefig('reponse-pid.png')
plt.show()
