#include <arpa/inet.h>
#include <stdio.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

int main() {
  int server_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (server_socket == -1) {
    perror("socket");
    return -1;
  }

  int optval = 1;
  setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(int));

  struct sockaddr_in server_info = {0};
  server_info.sin_family = AF_INET;
  server_info.sin_port = htons(9999);
  server_info.sin_addr.s_addr = INADDR_ANY;

  if (bind(server_socket, (struct sockaddr *)&server_info,
           sizeof(server_info)) == -1) {
    perror("bind");
    close(server_socket);
    return -1;
  }

  if (listen(server_socket, 0)) {
    perror("listen");
    close(server_socket);
    return -1;
  }

  fd_set current_sockets, ready_sockets;
  int max_fd = server_socket;

  FD_ZERO(&current_sockets);
  FD_SET(server_socket, &current_sockets);

  while (1) {
    ready_sockets = current_sockets;

    if (select(max_fd + 1, &ready_sockets, NULL, NULL, NULL) == -1) {
      perror("select");
      close(server_socket);
      return -1;
    }

    for (int i = 0; i <= max_fd; i++) {
      if (FD_ISSET(i, &ready_sockets)) {
        if (i == server_socket) {
          // Server socket
          struct sockaddr_in client_info = {0};
          unsigned int client_size = sizeof(client_info);

          int client_socket = accept(
              server_socket, (struct sockaddr *)&client_info, &client_size);
          if (client_socket == -1) {
            perror("accept");
            close(server_socket);
            return -1;
          }

          printf("client connected: fd: %d\n", client_socket);

          FD_SET(client_socket, &current_sockets);
          if (client_socket > max_fd) {
            max_fd = client_socket;
          }
        } else {
          // Client sockets
          char buf[4096];
          int bytes_read = recv(i, buf, sizeof(buf) - 1, 0);
          if (bytes_read == -1) {
            perror("recv");
            close(i);
            FD_CLR(i, &current_sockets);
            continue;
          }

          if (bytes_read == 0) {
            close(i);
            printf("client disconnected: fd: %d\n", i);
            FD_CLR(i, &current_sockets);
            continue;
          }

          buf[bytes_read] = '\0';

          int bytes_sent = send(i, buf, bytes_read, 0);
          if (bytes_sent <= 0) {
            close(i);
            FD_CLR(i, &current_sockets);
          }
        }
      }
    }
  }

  close(server_socket);
  return 0;
}
