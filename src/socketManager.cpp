#include "../header/socketManager.hpp"
#include <spdlog/spdlog.h>
#include <unistd.h>
#include <array>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>

SocketManager::SocketManager(int port) {
  serverSocket = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in serverAddress;
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(port);
  serverAddress.sin_addr.s_addr = INADDR_ANY;
  spdlog::info("Binding server socket (fd {}) to 0.0.0.0:{}...", serverSocket, port);
  if (bind(serverSocket, reinterpret_cast<sockaddr *>(&serverAddress),
          sizeof(serverAddress)) < 0) {
    int err = errno;
    spdlog::error("Failed to bind to 0.0.0.0:{}: {}", port,
                  std::strerror(err));
    close(serverSocket);
    throw std::system_error(
      err,
      std::generic_category(),
      "bind to socket failed"
    );
  }
  listen(serverSocket, 5);
  spdlog::info("Server listening on 0.0.0.0:{} (fd {})", port, serverSocket);
}

std::string SocketManager::readData()
{
  int clientSocket = accept(serverSocket, nullptr, nullptr);
  std::array<char, BUFFER_SIZE> buffer;
  ssize_t n = recv(clientSocket, buffer.data(), buffer.size(), 0);
  return (n > 0) ? std::string(buffer.data(), n) : "";
}

int SocketManager::fd()
{
  return serverSocket;
}

SocketManager::~SocketManager()noexcept { 
  spdlog::debug("SocketManager destroyed, closing server socket (fd {})", serverSocket);
  close(serverSocket); 
}