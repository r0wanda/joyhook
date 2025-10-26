main: main.cpp
	g++ -o joyhook main.cpp dev.cpp Message.cpp SwitchDevice.cpp UDPServer.cpp -std=c++20 -I/usr/include/libevdev-1.0 -Wall -ludev -levdev -pthread