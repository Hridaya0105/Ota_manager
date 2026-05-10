#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>

#define MSG_KEY 1234
#define SHM_KEY 5678

struct msg_buffer {
    long msg_type;
    char msg_text[100];
};

int msgid;
char *active;
int log_fd;

pid_t pidA, pidB;
pthread_t tid;

pthread_mutex_t lock;
volatile sig_atomic_t running = 1;

// -------- TIMESTAMP --------
void get_time(char *buffer) {
    time_t now = time(NULL);
    strcpy(buffer, ctime(&now));
    buffer[strlen(buffer)-1] = '\0'; // remove newline
}

// -------- LOG --------
void write_log(const char *text) {
    char timebuf[50];
    get_time(timebuf);

    pthread_mutex_lock(&lock);

    lseek(log_fd, 0, SEEK_END);

    char final[200];
    sprintf(final, "[%s] %s", timebuf, text);

    write(log_fd, final, strlen(final));

    pthread_mutex_unlock(&lock);
}

// -------- READ CONFIG --------
void read_config() {
    int fd = open("config.txt", O_RDONLY);
    if (fd < 0) {
        perror("config open failed");
        exit(1);
    }

    char buf[100];
    int bytes = read(fd, buf, sizeof(buf)-1);
    buf[bytes] = '\0';

    if (strstr(buf, "ACTIVE=B")) {
        *active = 'B';
    } else {
        *active = 'A';
    }

    close(fd);
}

// -------- THREAD --------
void* monitor_thread(void *arg) {
    while (running) {
        pthread_mutex_lock(&lock);
        printf("[Monitor] Active Partition: %c\n", *active);
        pthread_mutex_unlock(&lock);
        sleep(2);
    }
    return NULL;
}

// -------- UPDATE --------
void handle_update(int sig) {
    struct msg_buffer message;

    write_log("UPDATE triggered\n");

    message.msg_type = 2;
    strcpy(message.msg_text, "UPDATE B");

    msgsnd(msgid, &message, sizeof(message.msg_text), 0);
}

// -------- SWITCH --------
void handle_switch(int sig) {
    write_log("SWITCH triggered\n");

    pthread_mutex_lock(&lock);

    *active = (*active == 'A') ? 'B' : 'A';

    printf("[Manager] Switched to %c\n", *active);

    pthread_mutex_unlock(&lock);
}

// -------- EXIT --------
void handle_exit(int sig) {
    write_log("Shutdown\n");
    printf("\n[Manager] Shutdown signal received\n");
    running = 0;
}

int main() {

    pthread_mutex_init(&lock, NULL);

    msgid = msgget(MSG_KEY, 0666 | IPC_CREAT);
    int shmid = shmget(SHM_KEY, sizeof(char), 0666 | IPC_CREAT);

    active = (char *)shmat(shmid, NULL, 0);

    // -------- READ CONFIG --------
    read_config();

    system("mkdir -p logs");

    log_fd = open("logs/log.txt", O_CREAT | O_RDWR | O_TRUNC, 0666);

    signal(SIGUSR1, handle_update);
    signal(SIGUSR2, handle_switch);
    signal(SIGINT, handle_exit);

    // Fork A
    pidA = fork();
    if (pidA == 0) {
        execl("./partition", "partition", "A", NULL);
        exit(1);
    }

    // Fork B
    pidB = fork();
    if (pidB == 0) {
        execl("./partition", "partition", "B", NULL);
        exit(1);
    }

    pthread_create(&tid, NULL, monitor_thread, NULL);

    printf("Manager PID: %d\n", getpid());
    printf("Signals: UPDATE(SIGUSR1), SWITCH(SIGUSR2), EXIT(SIGINT)\n");

    while (running) sleep(1);

    pthread_cancel(tid);
    pthread_join(tid, NULL);

    kill(pidA, SIGTERM);
    kill(pidB, SIGTERM);

    waitpid(pidA, NULL, 0);
    waitpid(pidB, NULL, 0);

    msgctl(msgid, IPC_RMID, NULL);
    close(log_fd);

    printf("\nSystem Shutdown Cleanly\n");

    // -------- READ LOG --------
    int fd = open("logs/log.txt", O_RDONLY);
    char buffer[1024];

    printf("\n--- LOG CONTENT ---\n");

    int bytes;
    while ((bytes = read(fd, buffer, sizeof(buffer)-1)) > 0) {
        buffer[bytes] = '\0';
        printf("%s", buffer);
    }

    close(fd);

    return 0;
}
