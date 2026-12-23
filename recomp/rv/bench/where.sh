#!/bin/bash
# where.sh DIR SECONDS: rv.elf in DIR, its pc and registers after some seconds, with the guest's code there
W=${WORK:-$(cd "$(dirname "$0")/../../.." && pwd)/build/rv-bench}; H=$(cd "$(dirname "$0")" && pwd); cd "$1"
(timeout $(($2 + 5)) qemu-system-riscv32 -M virt -cpu rv32 -m 512M -bios none -kernel $W/rv.elf -semihosting-config enable=on,target=native -nographic -monitor unix:mon.sock,server,nowait -serial none > where.log 2>&1 &)
sleep $2
python3 -I - > pcs.txt <<'PY'
import socket,time,re
s=socket.socket(socket.AF_UNIX); s.connect('mon.sock'); time.sleep(.3); s.recv(9999)
for i in range(8):
    s.sendall(b'info registers\n'); time.sleep(.1); d=s.recv(99999).decode(errors='ignore')
    if not i: print(re.sub(r'\x1b\[[^m]*[A-Za-z]','',d)[:2600])
    print('PC',re.search(r'pc\s+([0-9a-f]+)',d).group(1))
PY
grep -E 'x[0-9]+/' pcs.txt | head -9; grep PC pcs.txt | sort | uniq -c
