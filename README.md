# Digital PID Speed Control of a Simulated DC Motor

This repository implements a real-time **closed-loop digital PID speed controller** in Python for a simulated armature-controlled DC motor (modeling the drive axes of the RawBot mobile platform). 

Communication between the C-based DC motor simulator and the Python control scripts is achieved via **POSIX shared memory** (`/run/shm`), while deterministic sampling is maintained using Linux cyclic timers (`SIGALRM`).

---

## Repository Structure

* `DCMotor-posix.c` & `DCMotorTypes.h` — C source files for the real-time DC motor simulator.
* `setU-posix.c` — C utility for open-loop manual voltage testing.
* `PID.py` — Standalone script defining the `PIDCtrl` class and validating the discrete step response against the continuous theoretical model (`reponse-pid.png`).
* `PID_control.py` — Main closed-loop digital PID controller using `SIGALRM` cyclic interrupts and POSIX shared memory.
* `SetTarget.py` — Command-line utility to update the target angular velocity (`TARGET_VALUE`) on the fly.
* `access-motor-data.py` & `cyclic-alarm-sample-code.py` — Reference scripts demonstrating shared memory mapping and cyclic alarms.

---

## Control Law Implementation

The continuous-time filtered PID controller:

$$C_{PID}(p) = K \left( 1 + \frac{1}{\tau_i \cdot p} + \frac{\tau_d \cdot p}{1 + \alpha \cdot p} \right)$$

is discretized with sampling period $T_e$ using the **bilinear transform** ($p \leftarrow \frac{2}{T_e}\frac{z - 1}{z + 1}$), yielding the recurrence equations implemented in `PIDCtrl`:

$$u_{int, k} = u_{int, k-1} + a_2 (\epsilon_k + \epsilon_{k-1})$$

$$u_{der, k} = b_1 u_{der, k-1} + b_2 (\epsilon_k - \epsilon_{k-1})$$

$$u_k = K (\epsilon_k + u_{int, k} + u_{der, k})$$

where:
* $a_2 = \frac{T_e}{2\tau_i}$
* $b_1 = \frac{2\alpha - T_e}{2\alpha + T_e}$
* $b_2 = \frac{2\tau_d}{2\alpha + T_e}$

---

## Prerequisites & Compilation

This project requires **Ubuntu / Linux** (or WSL2 on Windows) with `gcc` and `python3` installed.

If you have not yet compiled the C simulator binaries, navigate to the repository directory and run:

```bash
gcc DCMotor-posix.c -I. -lm -DPOSIX_STYLE -o ./DCMotor-posix
gcc setU-posix.c -I. -lm -DPOSIX_STYLE -o ./setU-posix
```

---

## How to Start and Run the Controller

Because `/run/shm` shared memory regions are cleared on system reboot, the processes **must be started in the exact order below** across three separate terminal tabs/windows.

### Step 1: Start the DC Motor Simulator (Terminal 1)
Navigate to the project folder and launch the motor simulator. This initializes the `DC_MOTOR_DATA` shared memory block.

```bash
cd ~/Downloads
./DCMotor-posix
```
*Leave this terminal running. It will continuously display armature current ($i$), angular velocity ($\omega$), and angular position ($\theta$).*

### Step 2: Start the Digital PID Controller (Terminal 2)
Open a second terminal tab (`Ctrl + Shift + T`), navigate to the project folder, and start the controller:

```bash
cd ~/Downloads
python3 PID_control.py
```
*This attaches to `DC_MOTOR_DATA`, creates the `TARGET_VALUE` shared memory block initialized to `0.0 rad/s`, and starts the `10 ms` cyclic control loop.*

### Step 3: Set a Target Speed (Terminal 3)
Open a third terminal tab (`Ctrl + Shift + T`) and command a desired angular velocity in $\text{rad/s}$ (for example, `30.0 rad/s`):

```bash
cd ~/Downloads
python3 SetTarget.py 30.0
```
*Watch Terminal 2: the controller will automatically adjust the armature voltage (clamped within $\pm 24\text{ V}$) until the motor's actual speed locks onto `30.00 rad/s`.*

You can repeat Step 3 at any time with different values (e.g., `15.0`, `-20.0`, or `0.0` to stop the motor).

---

## Shutting Down Safely

1. Press `Ctrl + C` in **Terminal 2** (`PID_control.py`). The script will automatically reset the motor armature voltage to `0.0 V` before exiting.
2. Press `Ctrl + C` in **Terminal 1** (`./DCMotor-posix`) to stop the simulator.