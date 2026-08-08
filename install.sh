sudo cmake --install build

echo "Make a cpu2led.service file with the following content and place it in /etc/systemd/system/ to run the CPU monitor as a service:\n\n"
cat <<EOL
[Unit]
Description=CPU Monitor LED Blinker
Documentation=https://github.com/cathxrsys/cpu2led
After=multi-user.target
Wants=multi-user.target

[Service]
Type=simple
User=root
ExecStart=/usr/local/bin/cpu2led
Restart=always
RestartSec=5
StandardOutput=null
StandardError=journal

NoNewPrivileges=yes
PrivateTmp=yes

[Install]
WantedBy=multi-user.target
EOL
echo "\nAfter creating the service file, run the following commands to enable and start the service:\n"
echo "sudo systemctl daemon-reload"
echo "sudo systemctl enable cpu2led.service"
echo "sudo systemctl start cpu2led.service"
echo "\nYou can check the status of the service with:\n"
echo "sudo systemctl status cpu2led.service"