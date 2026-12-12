import os
import mmap
import sys
import struct
import signal
import time

# 1. PID Controller Class (from Section 3)
class PIDCtrl:
    def __init__(self, k, ti, td, a, Te):
        self.k = k
        self.ti = ti
        self.td = td
        self.a = a
        self.Te = Te
        self.a2 = Te / (2.0 * ti)
        self.b1 = (2.0 * a - Te) / (2.0 * a + Te)
        self.b2 = (2.0 * td) / (2.0 * a + Te)
        self.e = 0.0
        self.u_der = 0.0
        self.u_int = 0.0
        self.u = 0.0

    def command(self, ecart):
        u_int1 = self.u_int + self.a2 * (ecart + self.e)
        u_der1 = self.b1 * self.u_der + self.b2 * (ecart - self.e)
        self.u = self.k * (ecart + u_int1 + u_der1)
        self.u_der = u_der1
        self.u_int = u_int1
        self.e = ecart
        return self.u

# 2. Shared Memory Setup
szSHARED_MEM_PREFIX = "/run/shm"
szPathMotor = szSHARED_MEM_PREFIX + "/DC_MOTOR_DATA"
szPathTarget = szSHARED_MEM_PREFIX + "/TARGET_VALUE"

# Open existing DC_MOTOR_DATA
try:
    size_motor = os.stat(szPathMotor).st_size
    fd_motor = os.open(szPathMotor, os.O_RDWR)
    map_motor = mmap.mmap(fd_motor, size_motor, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE)
except Exception as e:
    print("ERROR: Cannot open DC_MOTOR_DATA. Is ./DCMotor-posix running?")
    sys.exit(-1)

# Create new TARGET_VALUE shared memory (1 double = 8 bytes, initialized to 0.0)
fd_target = os.open(szPathTarget, os.O_CREAT | os.O_RDWR, 0o666)
os.ftruncate(fd_target, 8)
map_target = mmap.mmap(fd_target, 8, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE)
struct.pack_into("d", map_target, 0, 0.0)

# 3. Initialize PID Parameters (Tuned for this DC motor at Te = 0.01s)
Te = 0.01  # 10 ms sampling period
pid = PIDCtrl(k=0.8, ti=0.15, td=0.01, a=0.005, Te=Te)

# 4. Cyclic Alarm Handler
def signal_handler(signum, frame):
    # Read target speed (rad/s) from TARGET_VALUE
    target_w = struct.unpack_from("d", map_target, 0)[0]
    
    # Read current motor speed (index 2 in DCMotorData struct)
    motor_data = struct.unpack("ddddddddddd", map_motor[:])
    current_w = motor_data[2]
    
    # Calculate error and PID command
    ecart = target_w - current_w
    u_cmd = pid.command(ecart)
    
    # Saturate voltage between -24V and +24V (nominal motor limits)
    u_cmd = max(-24.0, min(24.0, u_cmd))
    
    # Write voltage command (index 0 in DCMotorData struct)
    struct.pack_into("d", map_motor, 0, u_cmd)

# Start the cyclic timer
signal.signal(signal.SIGALRM, signal_handler)
signal.setitimer(signal.ITIMER_REAL, Te, Te)

print("PID Speed Controller running! Use SetTarget.py in another terminal.")
print("Press Ctrl+C to stop.")

try:
    while True:
        signal.pause()
        target_w = struct.unpack_from("d", map_target, 0)[0]
        motor_data = struct.unpack("ddddddddddd", map_motor[:])
        print(f"Target: {target_w:6.2f} rad/s | Actual: {motor_data[2]:6.2f} rad/s | Voltage: {motor_data[0]:6.2f} V")
except KeyboardInterrupt:
    # Stop the motor safely on exit
    signal.setitimer(signal.ITIMER_REAL, 0, 0)
    struct.pack_into("d", map_motor, 0, 0.0)
    os.close(fd_motor)
    os.close(fd_target)
    print("\nController stopped and motor voltage reset to 0 V.")