import os
import mmap
import sys
import struct

if len(sys.argv) < 2:
    print("Usage: python3 SetTarget.py <target_speed_rad_s>")
    sys.exit(1)

szPathTarget = "/run/shm/TARGET_VALUE"

try:
    fd_target = os.open(szPathTarget, os.O_RDWR)
    map_target = mmap.mmap(fd_target, 8, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE)
    
    new_target = float(sys.argv[1])
    struct.pack_into("d", map_target, 0, new_target)
    print(f"Target speed updated to: {new_target} rad/s")
    
    os.close(fd_target)
except Exception as e:
    print("ERROR: Cannot access TARGET_VALUE. Make sure PID_control.py is running first.")