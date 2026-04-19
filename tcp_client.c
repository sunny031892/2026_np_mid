#include "sock_compat.h"
#include <time.h>

#if defined (_WIN32)
/*
 * Windows uses conio.h for keyboard event detection. While POSIX's
 * compliances uses standdard I/O input. 
 */
#include <conio.h>
#endif

int main(int argc, char* argv[])
{

#if defined (_WIN32)
    WSADATA sock_data;
    if (WSAStartup(MAKEWORD(2, 2), &sock_data))
    {
        fprintf(stderr, "Failed to initialize WinSock2\n");
        return 1;
    }
#endif

    char *dest_host = argv[1];
    char *username = argv[2]; // 接名字
    char *dest_port = (argc > 3) ? argv[3] : "8023"; // 沒有就預設8023

    if (argc < 3)
    {
        fprintf(stderr, "usage: chat_client chat_server your_name [port]\n");
        return 1;
    }

/*
 * We are not creating a bind-able socket, so you don't have to set
 * The AI_PASSIVE flag here.
 */

    printf("Configuraing remote address...\n");
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo *dest_address;
    int getaddr_result = getaddrinfo(
        dest_host,
        dest_port,
        &hints,
        &dest_address
    );

    if (getaddr_result)
    {
        fprintf(stderr, "getaddrinfo() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    printf("Remote Address is: ");
    char dest_addr_buf[100];
    char dest_port_buf[100];
    getnameinfo(
        dest_address->ai_addr,
        dest_address->ai_addrlen,
        dest_addr_buf,
        sizeof(dest_addr_buf),
        dest_port_buf,
        sizeof(dest_port_buf),
        NI_NUMERICHOST
    );
    printf("%s %s\n", dest_addr_buf, dest_port_buf);

    printf("Creating socket...\n");
    SOCKET socket_to_dest;
    socket_to_dest = socket(
        dest_address->ai_family,
        dest_address->ai_socktype,
        dest_address->ai_protocol
    );

    if (!ISVALIDSOCKET(socket_to_dest))
    {
        fprintf(stderr, "socket() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    printf("Connecting to the Chat Server...\n"); 
    int connect_result = connect(
        socket_to_dest,
        dest_address->ai_addr,
        dest_address->ai_addrlen
    );

    if (connect_result)
    {
        fprintf(stderr, "connect() failed. (%d)\n", GETSOCKETERRNO());
        return 1;
    }

    freeaddrinfo(dest_address);

    printf("Connected.\n");
    // 送名字給server
    send(socket_to_dest, username, strlen(username), 0);
    printf("Hello %s, to send message, enter text followed by enter.\n", username);

    while(1)
    {
        fd_set read_ready;
        FD_ZERO(&read_ready);
        FD_SET(socket_to_dest, &read_ready);

#if !defined(_WIN32)
/*
 * On POSIX compliance system, the function select() can also be used on I/O system.
 * stdin is the standard input of a console (which basically means keyboard.)
 * We use fileno() to obtain the descriptor of stdin, and place it in &read_ready.
 * You might be wondering that I didn't use any max_socket here. It is because
 * fileno(stdin) = 0.
 */
        FD_SET(fileno(stdin), &read_ready);
#endif

        struct timeval select_timeout;
        select_timeout.tv_sec = 0;
        select_timeout.tv_usec = 100000;

        int select_result = select(
            socket_to_dest + 1,
            &read_ready,
            0,
            0,
            &select_timeout
        );

        if (select_result < 0)
        {
            fprintf(stderr, "select() failed. (%d)\n", GETSOCKETERRNO());
            return 1;
        }

        if (FD_ISSET(socket_to_dest, &read_ready))
        {
            char received[4096];
            int bytes_received = recv(
                socket_to_dest,
                received,
                4096,
                0
            );
            if (bytes_received < 1)
            {
                printf("Connection closed by destination.\n");
                break;
            }
            printf("%.*s", bytes_received, received);
        }

#if defined(_WIN32)
        if (_kbhit())
        {
#else
        if (FD_ISSET(0, &read_ready))
        {
#endif
            char to_send[4096];
            if (!fgets(to_send, 4096, stdin))
            {
                break;
            }

            // 抓現在的時間
            time_t now = time(NULL);
            char *time_str = ctime(&now);
            time_str[strlen(time_str) - 1] = '\0'; // 把ctime預設的換行拿掉

            // 用一個大陣列存時間+名字+訊息
            char formatted_msg[1000]; 
            sprintf(formatted_msg, "%s : %s said: %s", time_str, username, to_send);
            
            int bytes_sent = send(
                socket_to_dest,
                formatted_msg,
                strlen(formatted_msg),
                0
            );
        }
    }
    printf("Closing Socket...\n");
    CLOSESOCKET(socket_to_dest);

#if defined(_WIN32)
    WSACleanup();
#endif

    printf("Finished.\n");
    return 0;
}

/*
 * For more information, please find
 * 1. https://learn.microsoft.com/zh-tw/cpp/c-runtime-library/reference/kbhit
 * 2. https://pubs.opengroup.org/onlinepubs/9799919799/functions/fileno.html
 */