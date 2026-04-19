#include "sock_compat.h"
#include <ctype.h>
#include <time.h>

int main()
{

#if defined (_WIN32)
    WSADATA sock_data;
    if (WSAStartup(MAKEWORD(2, 2), &sock_data))
    {
        fprintf(stderr, "Failed to initialize WinSock2\n");
        return 1;
    }
#endif

    // 伺服器啟動log
    FILE *startup_log = fopen("chat_log.txt", "a");
    if (startup_log) {
        time_t now = time(NULL);
        char *time_str = ctime(&now);
        fprintf(startup_log, "\n========================================\n");
        fprintf(startup_log, "[System] Server Started At: %s", time_str);
        fprintf(startup_log, "========================================\n\n");
        fclose(startup_log);
    }

    printf("Configuring local address...\n");
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo *bind_address;
    getaddrinfo(0, "8023", &hints, &bind_address);

    printf("Creating Socket...\n");
    SOCKET socket_listen;
    socket_listen = socket(
        bind_address->ai_family,
        bind_address->ai_socktype,
        bind_address->ai_protocol
    );

    if (!ISVALIDSOCKET(socket_listen))
    {
        fprintf(stderr, "socket() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    printf("Binding Socket to local address...\n");
    int bind_result = bind(
        socket_listen,
        bind_address->ai_addr,
        bind_address->ai_addrlen
    );

    if (bind_result)
    {
        fprintf(stderr, "bind() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    freeaddrinfo(bind_address);

    printf("Listening.... \n");
    int listen_result = listen(
        socket_listen,
        10
    );

    if (listen_result < 0)
    {
        fprintf(stderr, "listen() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    fd_set active_sockets;
    FD_ZERO(&active_sockets);
    FD_SET(socket_listen, &active_sockets);
    SOCKET max_socket = socket_listen;

    // 歷史紀錄的陣列(最多10則 每則1000)
    char chat_history[10][1000];
    int history_count = 0; // 目前記了幾則

    printf("Waiting for connections...\n");

    while (1)
    {
        fd_set read_ready;
        read_ready = active_sockets;
        
        int read_select_result = select(
            max_socket + 1,
            &read_ready,
            0,
            0,
            0
        );

        if (read_select_result < 0)
        {
            fprintf(stderr, "select() failed. (%d)\n", GETSOCKETERRNO());
            return 1;
        }

        SOCKET each_socket;
        for (each_socket = 1; each_socket <= max_socket; ++each_socket)
        {
            if (FD_ISSET(each_socket, &read_ready))
            {
                if (each_socket == socket_listen)
                {
                    struct sockaddr_storage client_address;
                    socklen_t client_address_length = sizeof(client_address);
                    SOCKET socket_client = accept(
                        socket_listen,
                        (struct sockaddr*) &client_address,
                        &client_address_length
                    );

                    if (!ISVALIDSOCKET(socket_client))
                    {
                        fprintf(stderr, "accept() failed. (%d)\n", GETSOCKETERRNO());
                        return 1;
                    }

                    FD_SET(socket_client, &active_sockets);
                    if (socket_client > max_socket)
                    {
                        max_socket = socket_client;
                    }

                    char client_address_literal[100];
                    getnameinfo(
                        (struct sockaddr*) &client_address,
                        client_address_length,
                        client_address_literal,
                        sizeof(client_address_literal),
                        0,
                        0,
                        NI_NUMERICHOST
                    );
                    printf("New connection from %s\n", client_address_literal);

                    // 印出誰進來了
                    char name_buffer[100];
                    int name_len = recv(socket_client, name_buffer, 99, 0);
                    if (name_len > 0) {
                        name_buffer[name_len] = '\0';

                        // server記錄誰來了
                        printf("User \"%s\" has joined the chat!\n", name_buffer);

                        // client廣播誰進來了
                        char welcome_msg[1000];
                        sprintf(welcome_msg, ">>> [System]: %s has joined the chat! <<<\n", name_buffer);
                        for (SOCKET b_sock = 1; b_sock <= max_socket; ++b_sock) {
                            // 檢查socket是不是活著的 排除server和剛進來的人
                            if (FD_ISSET(b_sock, &active_sockets) && b_sock != socket_listen && b_sock != socket_client) {
                                send(b_sock, welcome_msg, strlen(welcome_msg), 0);
                            }
                        }
                    }

                    // 把歷史紀錄傳給剛連進來的人
                    for (int i = 0; i < history_count; i++) {
                        send(socket_client, chat_history[i], strlen(chat_history[i]), 0);
                    }
                }
                else
                {
                    char received[1024];
                    int bytes_received = recv(
                        each_socket,
                        received,
                        1024,
                        0
                    );
                    if (bytes_received < 1)
                    {
                        FD_CLR(each_socket, &active_sockets);
                        CLOSESOCKET(each_socket);
                        continue;
                    }
                    else
                    {
                        // 在server畫面上也印出大家聊了什麼
                        printf("%.*s", bytes_received, received);

                        // 存txt
                        FILE *log_file = fopen("chat_log.txt", "a");
                        if (log_file) {
                            fprintf(log_file, "%.*s", bytes_received, received);
                            fclose(log_file);
                        }

                        // 更新最後10則歷史紀錄
                        char temp_msg[1000];
                        snprintf(temp_msg, sizeof(temp_msg), "%.*s", bytes_received, received);

                        if (history_count == 10) {
                            // 如果滿10則了 全部往前一格
                            for (int i = 0; i < 9; i++) {
                                strcpy(chat_history[i], chat_history[i+1]);
                            }
                            strcpy(chat_history[9], temp_msg); // 最新的一筆放最後面
                        } else {
                            // 還沒滿10則就直接加在後面
                            strcpy(chat_history[history_count], temp_msg);
                            history_count++;
                        }

                        // 走目前所有的 socket
                        for (SOCKET broadcast_socket = 1; broadcast_socket <= max_socket; ++broadcast_socket)
                        {
                            // 檢查這個socket是否在active_sockets中
                            if (FD_ISSET(broadcast_socket, &active_sockets))
                            {
                                // 不要把訊息傳給負責監聽連線的socket_listen
                                // 不要把訊息傳給自己
                                if (broadcast_socket != socket_listen && broadcast_socket != each_socket)
                                {
                                    // 把收到的訊息廣播發給broadcast_socket
                                    send(broadcast_socket, received, bytes_received, 0);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    printf("Closing listening socket...\n");
    CLOSESOCKET(socket_listen);

#if defined(_WIN32)
    WSACleanup();
#endif

    printf("Finished.\n");

    return 0;
}

/*
 * For more information, please find
 * 1. https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/sys_select.h.html
 * 2. https://pubs.opengroup.org/onlinepubs/9799919799/functions/pselect.html
 * 3. https://learn.microsoft.com/zh-tw/windows/win32/api/winsock2/nf-winsock2-select
 * Please be advised: select() on Windows is a function that only works with network socket.
 * While on POSIX compatible OS, it works on any I/O interface. 
 * Furthermore, the fundamental logic of fd_set data structure is different between Windows and POSIX
 * However, conceptually they are similar.
 */