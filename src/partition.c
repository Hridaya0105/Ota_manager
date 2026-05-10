#include <stdio.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <string.h>
#include <signal.h>

#define MSG_KEY 1234
#define SHM_KEY 5678

struct msg_buffer {
    long msg_type;
    char msg_text[100];
};

volatile sig_atomic_t running = 1;

void stop_partition(int sig) {
    running = 0;
}

int main(int argc, char *argv[]) {

    signal(SIGTERM, stop_partition);

    if (argc < 2) {
        printf("Partition name missing\n");
        return 1;
    }

    char *partition = argv[1];

    int msgid = msgget(MSG_KEY, 0666 | IPC_CREAT);
    if (msgid < 0) {
        perror("msgget failed");
        return 1;
    }

    int shmid = shmget(SHM_KEY, sizeof(char), 0666 | IPC_CREAT);
    if (shmid < 0) {
        perror("shmget failed");
        return 1;
    }

    char *active = (char *)shmat(shmid, NULL, 0);
    if (active == (void *)-1) {
        perror("shmat failed");
        return 1;
    }

    struct msg_buffer message;

    long my_type = (partition[0] == 'A') ? 1 : 2;

    printf("Partition %s started (PID: %d)\n", partition, getpid());

    while (running) {

        if (*active == partition[0]) {
            printf(">>> Partition %s ACTIVE\n", partition);
        } else {
            printf("Partition %s INACTIVE\n", partition);
        }

        if (msgrcv(msgid, &message, sizeof(message.msg_text), my_type, IPC_NOWAIT) != -1) {
            printf("Partition %s received: %s\n", partition, message.msg_text);
        }

        sleep(2);
    }

    printf("Partition %s shutting down...\n", partition);
    return 0;
}
