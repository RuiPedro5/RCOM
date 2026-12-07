exp2 part2 RCOM

ifocnfig e1 TUX4

if_e1: flags=4163<UP,BROADCAST,RUNNING,MULTICAST>  mtu 1500
        inet 172.16.40.254  netmask 255.255.255.0  broadcast 172.16.40.255
        inet6 fe80::ee75:cff:fec2:5149  prefixlen 64  scopeid 0x20<link>
        ether ec:75:0c:c2:51:49  txqueuelen 1000  (Ethernet)
        RX packets 1231  bytes 124771 (124.7 KB)
        RX errors 0  dropped 0  overruns 0  frame 0
        TX packets 364  bytes 45221 (45.2 KB)
        TX errors 0  dropped 9 overruns 0  carrier 0  collisions 0



ifconfig e2 tux 4~



if_e2: flags=4163<UP,BROADCAST,RUNNING,MULTICAST>  mtu 1500
        inet 172.16.41.253  netmask 255.255.255.0  broadcast 172.16.41.255
        inet6 fe80::ee75:cff:fec2:3cb0  prefixlen 64  scopeid 0x20<link>
        ether ec:75:0c:c2:3c:b0  txqueuelen 1000  (Ethernet)
        RX packets 741  bytes 92576 (92.5 KB)
        RX errors 0  dropped 0  overruns 0  frame 0
        TX packets 247  bytes 40084 (40.0 KB)
        TX errors 0  dropped 9 overruns 0  carrier 0  collisions 0
