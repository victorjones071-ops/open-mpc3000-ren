#!/bin/bash
set -e
sudo apt update && sudo apt install -y g++ make linux-headers-$(uname -r) libusb-1.0-0-dev libasound2-dev libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core zenity
echo 'SUBSYSTEM=="usb", ATTR{idVendor}=="09e8", MODE="0666"' | sudo tee /etc/udev/rules.d/99-akai-mpc.rules > /dev/null
sudo udevadm control --reload-rules && sudo udevadm trigger
if [ -d "ozzy_ref/linux" ]; then
  make -C ozzy_ref/linux && sudo make -C ozzy_ref/linux modules_install && sudo depmod -a
  echo "snd-usb-ozzy" | sudo tee /etc/modules-load.d/ozzy.conf > /dev/null
  sudo modprobe snd-usb-ozzy || true
fi
g++ -std=c++17 -O2 src/*.cpp -I/usr/include/libusb-1.0 -I/usr/include/SDL2 -lusb-1.0 -lasound -lSDL2 -lSDL2_ttf -lpthread -o OpenMPC3000
echo "Done! Replug MPC Renaissance and run ./OpenMPC3000"
