#include <iostream>
#include <memory>
#include <poll.h>
#include <unistd.h>
#include "header/socketManager.hpp"
#include <spdlog/spdlog.h>

constexpr int KEYBOARD_INTERRUP_FD = 0;
constexpr int SOCKET_FD = 1;

int main() {
    spdlog::info("cachingProxy starting...");
    std::unique_ptr<SocketManager> socketManagerPtr= nullptr;
    try{
        socketManagerPtr = std::make_unique<SocketManager>(3000);
    }
    catch(std::system_error serr) {
        spdlog::critical("Failed to start server on port 3000: {}. Exiting.", serr.what());
        return -1;
    }

    bool running = true;
    
    pollfd fds[] = {
        {.fd = STDIN_FILENO, .events = POLLIN, .revents = 0},
        {.fd = socketManagerPtr->fd(), .events = POLLIN, .revents = 0},
    };
    while(running) {
        int ready = poll(fds, 2 , -1); // -1 means there is no time to wait hence no timeout
        if(ready < 0) {
            if (errno == EINTR) { // only error that can be fixed later else should exit the loop
                spdlog::debug("poll interrupted by a signal, retrying");
                continue;                       // harmless, wait again
            }

            spdlog::critical("poll failed: {}", std::strerror(errno));
            break;                              // real error: leave the loop and shut down cleanly
        }
        else {
            if(fds[KEYBOARD_INTERRUP_FD].revents & POLLIN) {
                std::string line;
                std::getline(std::cin, line);
                running = false; // Any keyboard press breaks the loop
                continue;
            }

            if (fds[SOCKET_FD].revents & (POLLERR | POLLNVAL)) {
                spdlog::critical("server socket is invalid, shutting down");
                break;
            }

            if(fds[SOCKET_FD].revents & POLLIN) {
                spdlog::info("Received request:\n{}", socketManagerPtr->readData());
            }


        }
    }

    spdlog::info("Graceful shutdown...");
}