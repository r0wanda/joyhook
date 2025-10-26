#include <map>
#include <array>
#include <atomic>
#include <vector>
#include <string>
#include <csignal>
#include <cstring>
#include "utils.hpp"
#include "UDPServer.hpp"
#include "HandleDevices.hpp"
#include "modules/argparse.hpp"

using namespace std;

atomic_bool *mainStopEvent;
void sigHandle(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        cout << "Stopping servers..." << endl;
        *mainStopEvent = false;
    }
}

int main(int argc, char **argv) {
    UDPServer::initLocale();

    argparse::ArgumentParser prog("joyhook", "1.0.0");
    bool verbose = false;
    char *host = nullptr;
    string _host;
    unsigned int port = UDP_DEF_PORT;
    bool leftOnly = false;
    bool rightOnly = false;
    prog.add_argument("-v", "--verbose").help("Show debug messages").flag().store_into(verbose);
    prog.add_argument("--ip").help("Set custop ip, default 127.0.0.1").default_value("").store_into(_host);
    prog.add_argument("-p", "--port").help("Set custom port, default " + to_string(UDP_DEF_PORT)).store_into(port);
    auto &motion = prog.add_mutually_exclusive_group();
    motion.add_argument("-l", "--left-only").help("Use only left Joy-Cons for combined device motion").store_into(leftOnly);
    motion.add_argument("-r", "--right-only").help("Use only right Joy-Cons for combined device motion").store_into(rightOnly);
    prog.parse_args(argc, argv);
    if (!_host.empty()) strncpy(host, _host.c_str(), _host.size());

    mainStopEvent = new atomic_bool(true);
    signal(SIGINT, sigHandle);
    signal(SIGTERM, sigHandle);
    HandleDevices handle(mainStopEvent, verbose, leftOnly, rightOnly, host, port);

    return 0;
}
