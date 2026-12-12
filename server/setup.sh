#!/bin/sh
# sets up the rewinders matchmaker on a fresh ubuntu or debian server. run it as root:
#   curl -fsSL https://raw.githubusercontent.com/FilledDown/Rewinders/main/server/setup.sh | sudo sh
# run it again any time to update to the latest code.
set -e
RAW=https://raw.githubusercontent.com/FilledDown/Rewinders/main
apt-get update -y
apt-get install -y g++ curl
mkdir -p /opt/rewinders/code /opt/rewinders/server
curl -fsSL "$RAW/code/lobby.h" -o /opt/rewinders/code/lobby.h
curl -fsSL "$RAW/server/main.cpp" -o /opt/rewinders/server/main.cpp
g++ -O2 -std=c++20 /opt/rewinders/server/main.cpp -o /usr/local/bin/rewinders-lobby
id rewinders >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin rewinders
cat > /etc/systemd/system/rewinders-lobby.service <<UNIT
[Unit]
Description=Rewinders matchmaker
After=network-online.target
Wants=network-online.target

[Service]
ExecStartPre=+/bin/sh -c 'command -v iptables >/dev/null 2>&1 && (iptables -C INPUT -p udp --dport 27021 -j ACCEPT 2>/dev/null || iptables -I INPUT -p udp --dport 27021 -j ACCEPT) || true'
ExecStart=/usr/local/bin/rewinders-lobby
User=rewinders
Restart=always
RestartSec=2

[Install]
WantedBy=multi-user.target
UNIT
systemctl daemon-reload
systemctl enable rewinders-lobby
systemctl restart rewinders-lobby
# open the port on the box itself (the cloud provider's firewall is separate, open UDP 27021 there too)
if command -v ufw >/dev/null 2>&1; then ufw allow 27021/udp || true; fi
if command -v iptables >/dev/null 2>&1; then iptables -C INPUT -p udp --dport 27021 -j ACCEPT 2>/dev/null || iptables -I INPUT -p udp --dport 27021 -j ACCEPT || true; fi
sleep 1
systemctl --no-pager status rewinders-lobby | head -5
echo
echo "done. this server's public IP is: $(curl -fsS https://api.ipify.org || echo 'unknown')"
echo "put that IP in server.txt in the repo and every copy of the game will use it."
