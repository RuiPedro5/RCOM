barraarr#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define FTP_PORT  21
#define REPLY_LEN 1024

typedef struct {
    char *user, *pass, *host, *path, *file;
} dadosurl;

static void fail(const char *phase) {
    fprintf(stderr, "\n*** FAILED in phase: %s\n", phase);
    exit(1);
}

static void parse_url(char *s, dadosurl *u) {
    char *barra, *arroba, *doispontos;

    if (strncmp(s, "ftp://", 6) != 0) fail("URL parsing (must start with ftp://)");
    s += 6;

    barra = strchr(s, '/');                   
    if (!barra || barra[1] == '\0') fail("URL parsing (missing path)");
    *barra = '\0';
    u->path = barra + 1;

    arroba = strrchr(s, '@');                      
    if (arroba) {
        *arroba = '\0';
        u->host = arroba + 1;
        u->user = s;
        doispontos = strchr(s, ':');
        if (doispontos) {
            *doispontos = '\0';
            u->pass = doispontos + 1;
        } else {
            u->pass = "anonymous@";
        }
    } else {                                 
        u->host = s;
        u->user = "anonymous";
        u->pass = "anonymous@";
    }

    u->file = strrchr(u->path, '/');           
    u->file = u->file ? u->file + 1 : u->path;

    if (*u->host == '\0' || *u->file == '\0') fail("URL parsing (empty host or file name)");
}

static int tcp_connect(const char *ip, int port) {
    struct sockaddr_in addr;
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) { perror("socket()"); return -1; }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr(ip);
    addr.sin_port = htons(port);

    if (connect(fd, (struct sockaddr *) &addr, sizeof(addr)) < 0) {
        perror("connect()");
        close(fd);
        return -1;
    }
    return fd;
}

static int read_reply(FILE *ctl, char *reply) {
    for (;;) {
        if (!fgets(reply, REPLY_LEN, ctl)) return -1;
        printf("< %s", reply);
        if (isdigit(reply[0]) && isdigit(reply[1]) && isdigit(reply[2]) && reply[3] == ' ')
            return atoi(reply);
    }
}

static void ftp_cmd(int fd, FILE *ctl, const char *cmd, int expected,
                    const char *phase, char *reply) {
    int code;

    printf("> %s", cmd);
    if (write(fd, cmd, strlen(cmd)) < 0) fail(phase);
    code = read_reply(ctl, reply);
    if (code < 0 || code / 100 != expected) fail(phase);
}

int main(int argc, char *argv[]) {
    char url_buf[1024], cmd[1100], reply[REPLY_LEN], buf[8192], ip[INET_ADDRSTRLEN];
    dadosurl u;
    struct hostent *h;
    int ctl_fd, data_fd, h1, h2, h3, h4, p1, p2;
    FILE *ctl, *out;
    char *paren;
    ssize_t n;
    long total = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return 1;
    }

    if (strlen(argv[1]) >= sizeof(url_buf)) fail("URL parsing (URL too long)");
    strcpy(url_buf, argv[1]);
    parse_url(url_buf, &u);
    printf("user=%s host=%s path=%s file=%s\n", u.user, u.host, u.path, u.file);

    h = gethostbyname(u.host);
    if (h == NULL) {
        herror("gethostbyname()");
        fail("DNS resolution");
    }
    strcpy(ip, inet_ntoa(*((struct in_addr *) h->h_addr)));
    printf("Resolved %s -> %s\n", h->h_name, ip);

    ctl_fd = tcp_connect(ip, FTP_PORT);
    if (ctl_fd < 0) fail("control connection");
    ctl = fdopen(ctl_fd, "r");                 
    if (ctl == NULL) fail("control connection");
    if (read_reply(ctl, reply) / 100 != 2) fail("server greeting");

    snprintf(cmd, sizeof(cmd), "USER %s\r\n", u.user);
    ftp_cmd(ctl_fd, ctl, cmd, 3, "login (USER)", reply);
    snprintf(cmd, sizeof(cmd), "PASS %s\r\n", u.pass);
    ftp_cmd(ctl_fd, ctl, cmd, 2, "login (PASS)", reply);

    ftp_cmd(ctl_fd, ctl, "TYPE I\r\n", 2, "TYPE I", reply);

    ftp_cmd(ctl_fd, ctl, "PASV\r\n", 2, "PASV", reply);
    paren = strchr(reply, '(');
    if (!paren || sscanf(paren, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6)
        fail("PASV reply parsing");
    snprintf(ip, sizeof(ip), "%d.%d.%d.%d", h1, h2, h3, h4);
    printf("Data connection -> %s:%d\n", ip, p1 * 256 + p2);

    data_fd = tcp_connect(ip, p1 * 256 + p2);
    if (data_fd < 0) fail("data connection");

    snprintf(cmd, sizeof(cmd), "RETR %s\r\n", u.path);
    ftp_cmd(ctl_fd, ctl, cmd, 1, "RETR (file not found / no permission?)", reply);

    out = fopen(u.file, "wb");
    if (out == NULL) {
        perror("fopen()");
        fail("creating local file");
    }
    while ((n = read(data_fd, buf, sizeof(buf))) > 0) {
        if (fwrite(buf, 1, n, out) != (size_t) n) fail("writing local file");
        total += n;
    }
    if (n < 0) {
        perror("read()");
        fail("data transfer");
    }
    fclose(out);
    close(data_fd);

    if (read_reply(ctl, reply) / 100 != 2) fail("transfer completion (226)");
    printf("\nDownloaded %ld bytes to ./%s\n", total, u.file);

   
    ftp_cmd(ctl_fd, ctl, "QUIT\r\n", 2, "QUIT", reply);
    fclose(ctl);                                
    return 0;
}
